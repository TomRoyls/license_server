import { test, expect } from '@playwright/test';

const APP_URL = process.env.APP_URL || 'http://localhost:8080';

test.describe('Licenses Management', () => {
  let appId: number;
  let appSlug: string;

  test.beforeAll(async ({ browser }) => {
    appSlug = `lic-test-app-${Date.now()}`;
    const ctx = await browser.newContext({ storageState: '.auth/admin.json' });
    const req = ctx.request;
    const res = await req.post(`${APP_URL}/api/v1/apps`, {
      data: { slug: appSlug, name: 'License Test App' },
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

  test.beforeEach(async ({ page }) => {
    await page.goto(`${APP_URL}/#/licenses`);
    await page.waitForLoadState('networkidle');
  });

  test('licenses page renders with heading', async ({ page }) => {
    await expect(page.locator('h1')).toContainText('Licenses');
    await expect(page.locator('button:has-text("Create License")')).toBeVisible();
  });

  test('create a subscription license via API', async ({ page }) => {
    const res = await page.request.post(`${APP_URL}/api/v1/licenses`, {
      data: {
        license_type: 'subscription',
        name: 'Basic Plan',
        app_ids: [appId],
        subscription: { seats: 10 },
      },
    });
    expect(res.status()).toBe(201);
    const license = await res.json();
    expect(license.license_type).toBe('subscription');
    expect(license.name).toBe('Basic Plan');
    expect(Array.isArray(license.assignments)).toBeTruthy();

    await page.request.delete(`${APP_URL}/api/v1/licenses/${license.id}`);
  });

  test('create a perpetual license via API', async ({ page }) => {
    const res = await page.request.post(`${APP_URL}/api/v1/licenses`, {
      data: {
        license_type: 'perpetual',
        name: 'Perpetual License',
        app_ids: [appId],
      },
    });
    expect(res.status()).toBe(201);
    const license = await res.json();
    expect(license.license_type).toBe('perpetual');
    expect(Array.isArray(license.assignments)).toBeTruthy();

    await page.request.delete(`${APP_URL}/api/v1/licenses/${license.id}`);
  });

  test('create a token license via API', async ({ page }) => {
    const res = await page.request.post(`${APP_URL}/api/v1/licenses`, {
      data: {
        license_type: 'token',
        name: 'Token Pack',
        app_ids: [appId],
        initial_balance: 1000,
      },
    });
    expect(res.status()).toBe(201);
    const license = await res.json();
    expect(license.license_type).toBe('token');

    await page.request.delete(`${APP_URL}/api/v1/licenses/${license.id}`);
  });

  test('create a free quota license via API', async ({ page }) => {
    const res = await page.request.post(`${APP_URL}/api/v1/licenses`, {
      data: {
        license_type: 'free_quota',
        name: 'Free Tier',
        app_ids: [appId],
        amount: 100,
        reset_period: 'monthly',
      },
    });
    expect(res.status()).toBe(201);
    const license = await res.json();
    expect(license.license_type).toBe('free_quota');

    await page.request.delete(`${APP_URL}/api/v1/licenses/${license.id}`);
  });

  test('list licenses returns array', async ({ page }) => {
    const res = await page.request.get(`${APP_URL}/api/v1/licenses`);
    expect(res.status()).toBe(200);
    const licenses = await res.json();
    expect(Array.isArray(licenses)).toBeTruthy();
  });

  test('list licenses filtered by app_id', async ({ page }) => {
    const createRes = await page.request.post(`${APP_URL}/api/v1/licenses`, {
      data: {
        license_type: 'perpetual',
        name: 'Filter Test License',
        app_ids: [appId],
      },
    });
    expect(createRes.status()).toBe(201);
    const created = await createRes.json();

    const listRes = await page.request.get(`${APP_URL}/api/v1/licenses?app_id=${appId}`);
    expect(listRes.status()).toBe(200);
    const licenses = await listRes.json();
    expect(Array.isArray(licenses)).toBeTruthy();
    const found = licenses.find((l: { id: number }) => l.id === created.id);
    expect(found).toBeTruthy();

    await page.request.delete(`${APP_URL}/api/v1/licenses/${created.id}`);
  });

  test('delete a license', async ({ page }) => {
    const createRes = await page.request.post(`${APP_URL}/api/v1/licenses`, {
      data: {
        license_type: 'perpetual',
        name: 'To Delete',
        app_ids: [appId],
      },
    });
    expect(createRes.status()).toBe(201);
    const created = await createRes.json();

    const deleteRes = await page.request.delete(`${APP_URL}/api/v1/licenses/${created.id}`);
    expect(deleteRes.status()).toBe(204);

    const getRes = await page.request.get(`${APP_URL}/api/v1/licenses/${created.id}`);
    expect(getRes.status()).toBe(404);
  });

  test('assign a license to a user and verify', async ({ page }) => {
    const createRes = await page.request.post(`${APP_URL}/api/v1/licenses`, {
      data: {
        license_type: 'perpetual',
        name: 'Assignable License',
        app_ids: [appId],
      },
    });
    expect(createRes.status()).toBe(201);
    const license = await createRes.json();

    const assignRes = await page.request.post(`${APP_URL}/api/v1/licenses/${license.id}/assignments`, {
      data: { owner_type: 'user', owner_id: 1 },
    });
    expect(assignRes.status()).toBe(201);
    const assignment = await assignRes.json();
    expect(assignment.owner_type).toBe('user');
    expect(assignment.owner_id).toBe(1);
    expect(assignment.license_id).toBe(license.id);
    expect('start_date' in assignment).toBeTruthy();
    expect('end_date' in assignment).toBeTruthy();
    expect('renew_date' in assignment).toBeTruthy();

    const getRes = await page.request.get(`${APP_URL}/api/v1/licenses/${license.id}`);
    const full = await getRes.json();
    expect(full.assignments.length).toBe(1);
    expect(full.assignments[0].owner_type).toBe('user');

    await page.request.delete(`${APP_URL}/api/v1/licenses/${license.id}`);
  });

  test('assign subscription license with dates', async ({ page }) => {
    const createRes = await page.request.post(`${APP_URL}/api/v1/licenses`, {
      data: {
        license_type: 'subscription',
        name: 'Dated Subscription',
        app_ids: [appId],
        subscription: { seats: 5 },
      },
    });
    expect(createRes.status()).toBe(201);
    const license = await createRes.json();

    const assignRes = await page.request.post(`${APP_URL}/api/v1/licenses/${license.id}/assignments`, {
      data: {
        owner_type: 'user',
        owner_id: 1,
        start_date: '2024-01-01T00:00:00Z',
        end_date: '2025-01-01T00:00:00Z',
      },
    });
    expect(assignRes.status()).toBe(201);
    const assignment = await assignRes.json();
    expect(assignment.start_date).not.toBeNull();
    expect(assignment.end_date).not.toBeNull();
    expect(assignment.renew_date).toBeNull();

    await page.request.delete(`${APP_URL}/api/v1/licenses/${license.id}`);
  });

  test('assign same license to multiple users', async ({ page }) => {
    const createRes = await page.request.post(`${APP_URL}/api/v1/licenses`, {
      data: {
        license_type: 'subscription',
        name: 'Multi-User License',
        app_ids: [appId],
        subscription: { seats: 50 },
      },
    });
    expect(createRes.status()).toBe(201);
    const license = await createRes.json();

    for (const uid of [1, 2, 3]) {
      const aRes = await page.request.post(`${APP_URL}/api/v1/licenses/${license.id}/assignments`, {
        data: { owner_type: 'user', owner_id: uid },
      });
      expect(aRes.status()).toBe(201);
    }

    const listRes = await page.request.get(`${APP_URL}/api/v1/licenses/${license.id}/assignments`);
    expect(listRes.status()).toBe(200);
    const assignments = await listRes.json();
    expect(assignments.length).toBe(3);

    await page.request.delete(`${APP_URL}/api/v1/licenses/${license.id}`);
  });

  test('unassign removes assignment', async ({ page }) => {
    const createRes = await page.request.post(`${APP_URL}/api/v1/licenses`, {
      data: {
        license_type: 'perpetual',
        name: 'Unassign Test License',
        app_ids: [appId],
      },
    });
    expect(createRes.status()).toBe(201);
    const license = await createRes.json();

    const assignRes = await page.request.post(`${APP_URL}/api/v1/licenses/${license.id}/assignments`, {
      data: { owner_type: 'user', owner_id: 1 },
    });
    expect(assignRes.status()).toBe(201);
    const assignment = await assignRes.json();

    const unassignRes = await page.request.delete(
      `${APP_URL}/api/v1/licenses/${license.id}/assignments/${assignment.id}`,
    );
    expect(unassignRes.status()).toBe(204);

    const getRes = await page.request.get(`${APP_URL}/api/v1/licenses/${license.id}`);
    const full = await getRes.json();
    expect(full.assignments.length).toBe(0);

    await page.request.delete(`${APP_URL}/api/v1/licenses/${license.id}`);
  });

  test('licenses UI shows list after creation', async ({ page }) => {
    const createRes = await page.request.post(`${APP_URL}/api/v1/licenses`, {
      data: {
        license_type: 'subscription',
        name: 'UI Visible License',
        app_ids: [appId],
        subscription: { seats: 5 },
      },
    });
    expect(createRes.status()).toBe(201);
    const created = await createRes.json();

    await page.reload();
    await page.waitForLoadState('networkidle');
    await expect(page.locator('text=UI Visible License')).toBeVisible();

    await page.request.delete(`${APP_URL}/api/v1/licenses/${created.id}`);
  });
});
