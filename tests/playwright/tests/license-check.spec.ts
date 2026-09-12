import { test, expect, APIRequestContext } from '@playwright/test';

const APP_URL = process.env.APP_URL || 'http://localhost:8080';

async function deleteLicense(request: APIRequestContext, id: number): Promise<void> {
  const res = await request.delete(`${APP_URL}/api/v1/licenses/${id}`);
  expect(res.status()).toBe(204);
}

async function createLicense(
  request: APIRequestContext,
  appId: number,
  body: Record<string, unknown>,
): Promise<{ id: number }> {
  const res = await request.post(`${APP_URL}/api/v1/licenses`, {
    data: { app_ids: [appId], ...body },
  });
  expect(res.status()).toBe(201);
  return await res.json();
}

test.describe('License Check & Consumption API', () => {
  let appId: number;
  let appSlug: string;

  test.beforeAll(async ({ browser }) => {
    appSlug = `lic-check-app-${Date.now()}`;
    const ctx = await browser.newContext({ storageState: '.auth/admin.json' });
    const res = await ctx.request.post(`${APP_URL}/api/v1/apps`, {
      data: { slug: appSlug, name: 'License Check App' },
    });
    expect(res.status()).toBe(201);
    const app = await res.json();
    appId = app.id;
    await ctx.close();
  });

  test.afterAll(async ({ browser }) => {
    if (appId) {
      const ctx = await browser.newContext({ storageState: '.auth/admin.json' });
      await ctx.request.delete(`${APP_URL}/api/v1/apps/${appId}`);
      await ctx.close();
    }
  });

  test('auth/me returns enriched profile', async ({ request }) => {
    const res = await request.get(`${APP_URL}/api/v1/auth/me`);
    expect(res.status()).toBe(200);
    const me = await res.json();
    expect(me.id).toBeTruthy();
    expect(me.external_id).toBe('test-admin-user');
    expect(me.email).toBe('admin@example.com');
    expect(me.name).toBe('Test Admin');
    expect(me.is_admin).toBe(true);
    expect(Array.isArray(me.groups)).toBeTruthy();
    expect(me.groups).toContain('license-admins');
  });

  test('check grants access for assigned perpetual license', async ({ request }) => {
    const license = await createLicense(request, appId, {
      license_type: 'perpetual',
      name: 'Check Perpetual',
    });
    const assign = await request.post(
      `${APP_URL}/api/v1/licenses/${license.id}/assignments`,
      { data: { owner_type: 'user', owner_id: 1 } },
    );
    expect(assign.status()).toBe(201);

    const res = await request.get(`${APP_URL}/api/v1/check?app=${appSlug}`);
    expect(res.status()).toBe(200);
    const body = await res.json();
    expect(body.granted).toBe(true);

    await deleteLicense(request, license.id);
  });

  test('check denies access without assignment', async ({ request }) => {
    const license = await createLicense(request, appId, {
      license_type: 'perpetual',
      name: 'Unassigned Perpetual',
    });

    // Distinguishes "license exists but unassigned to this user" from
    // "app has no licenses at all" — both must be denied, this is the former.
    const res = await request.get(`${APP_URL}/api/v1/check?app=${appSlug}`);
    expect(res.status()).toBe(403);
    const body = await res.json();
    expect(body.granted).toBe(false);

    await deleteLicense(request, license.id);
  });

  test('check works for floating subscription (no deadlock)', async ({ request }) => {
    const license = await createLicense(request, appId, {
      license_type: 'subscription',
      name: 'Floating Sub',
      subscription: { seats: 2, is_floating: true },
    });
    const assign = await request.post(
      `${APP_URL}/api/v1/licenses/${license.id}/assignments`,
      { data: { owner_type: 'user', owner_id: 1 } },
    );
    expect(assign.status()).toBe(201);

    // Regression test: this request used to deadlock the entire server
    // (nested db_.execute on a held mutex). It must respond, quickly.
    const res = await request.get(`${APP_URL}/api/v1/check?app=${appSlug}`);
    expect(res.status()).toBe(200);
    const body = await res.json();
    expect(body.granted).toBe(true);

    await deleteLicense(request, license.id);
  });

  test('token consumption happy path and validation', async ({ request }) => {
    const license = await createLicense(request, appId, {
      license_type: 'token',
      name: 'Token Pool',
      initial_balance: 100,
    });
    const assign = await request.post(
      `${APP_URL}/api/v1/licenses/${license.id}/assignments`,
      { data: { owner_type: 'user', owner_id: 1 } },
    );
    expect(assign.status()).toBe(201);

    const ok = await request.post(`${APP_URL}/api/v1/tokens/consume`, {
      data: { license_id: license.id, amount: 10, reason: 'e2e test' },
    });
    expect(ok.status()).toBe(200);
    expect(await ok.json()).toEqual({ consumed: 10 });

    // C2 regression: negative amount must be rejected, not mint tokens
    const negative = await request.post(`${APP_URL}/api/v1/tokens/consume`, {
      data: { license_id: license.id, amount: -50 },
    });
    expect(negative.status()).toBe(400);

    const zero = await request.post(`${APP_URL}/api/v1/tokens/consume`, {
      data: { license_id: license.id, amount: 0 },
    });
    expect(zero.status()).toBe(400);

    const float = await request.post(`${APP_URL}/api/v1/tokens/consume`, {
      data: { license_id: license.id, amount: 1.5 },
    });
    expect(float.status()).toBe(400);

    const insufficient = await request.post(`${APP_URL}/api/v1/tokens/consume`, {
      data: { license_id: license.id, amount: 1000 },
    });
    expect(insufficient.status()).toBe(409);

    // Negative attempts must not have inflated the balance: 90 remaining,
    // consuming exactly 90 succeeds; one more unit fails.
    const drain = await request.post(`${APP_URL}/api/v1/tokens/consume`, {
      data: { license_id: license.id, amount: 90 },
    });
    expect(drain.status()).toBe(200);
    const extra = await request.post(`${APP_URL}/api/v1/tokens/consume`, {
      data: { license_id: license.id, amount: 1 },
    });
    expect(extra.status()).toBe(409);

    await deleteLicense(request, license.id);
  });

  test('token consumption requires an active assignment', async ({ request }) => {
    const license = await createLicense(request, appId, {
      license_type: 'token',
      name: 'Foreign Token Pool',
      initial_balance: 100,
    });

    const res = await request.post(`${APP_URL}/api/v1/tokens/consume`, {
      data: { license_id: license.id, amount: 1 },
    });
    expect(res.status()).toBe(403);

    await deleteLicense(request, license.id);
  });

  test('floating checkout, seat limits, ttl validation and checkin', async ({ request }) => {
    const license = await createLicense(request, appId, {
      license_type: 'subscription',
      name: 'Floating Seats',
      subscription: { seats: 1, is_floating: true },
    });
    const assign = await request.post(
      `${APP_URL}/api/v1/licenses/${license.id}/assignments`,
      { data: { owner_type: 'user', owner_id: 1 } },
    );
    expect(assign.status()).toBe(201);

    const ttlZero = await request.post(`${APP_URL}/api/v1/floating/checkout`, {
      data: { license_id: license.id, ttl_seconds: 0 },
    });
    expect(ttlZero.status()).toBe(400);

    const ttlHuge = await request.post(`${APP_URL}/api/v1/floating/checkout`, {
      data: { license_id: license.id, ttl_seconds: 100000000 },
    });
    expect(ttlHuge.status()).toBe(400);

    const checkout = await request.post(`${APP_URL}/api/v1/floating/checkout`, {
      data: { license_id: license.id, ttl_seconds: 300 },
    });
    expect(checkout.status()).toBe(200);

    const exhausted = await request.post(`${APP_URL}/api/v1/floating/checkout`, {
      data: { license_id: license.id, ttl_seconds: 300 },
    });
    expect(exhausted.status()).toBe(409);

    const checkin = await request.post(`${APP_URL}/api/v1/floating/checkin`, {
      data: { license_id: license.id },
    });
    expect(checkin.status()).toBe(204);

    const recheckout = await request.post(`${APP_URL}/api/v1/floating/checkout`, {
      data: { license_id: license.id, ttl_seconds: 300 },
    });
    expect(recheckout.status()).toBe(200);

    await request.post(`${APP_URL}/api/v1/floating/checkin`, {
      data: { license_id: license.id },
    });
    await deleteLicense(request, license.id);
  });

  test('floating checkout requires an active assignment', async ({ request }) => {
    const license = await createLicense(request, appId, {
      license_type: 'subscription',
      name: 'Foreign Floating',
      subscription: { seats: 5, is_floating: true },
    });

    const res = await request.post(`${APP_URL}/api/v1/floating/checkout`, {
      data: { license_id: license.id, ttl_seconds: 60 },
    });
    expect(res.status()).toBe(403);

    await deleteLicense(request, license.id);
  });

  test('free quota usage is consumed per check and exhausts', async ({ request }) => {
    const license = await createLicense(request, appId, {
      license_type: 'free_quota',
      name: 'Limited Free Tier',
      amount: 2,
      reset_period: 'never',
    });
    const assign = await request.post(
      `${APP_URL}/api/v1/licenses/${license.id}/assignments`,
      { data: { owner_type: 'user', owner_id: 1 } },
    );
    expect(assign.status()).toBe(201);

    const first = await request.get(`${APP_URL}/api/v1/check?app=${appSlug}`);
    expect(first.status()).toBe(200);
    expect((await first.json()).granted).toBe(true);

    const second = await request.get(`${APP_URL}/api/v1/check?app=${appSlug}`);
    expect(second.status()).toBe(200);
    expect((await second.json()).granted).toBe(true);

    const third = await request.get(`${APP_URL}/api/v1/check?app=${appSlug}`);
    expect(third.status()).toBe(403);

    await deleteLicense(request, license.id);
  });
});
