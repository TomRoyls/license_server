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
        owner_type: 'user',
        owner_id: 1,
        app_ids: [appId],
        subscription: { seats: 10, start_date: '2024-01-01T00:00:00Z' },
      },
    });
    expect(res.status()).toBe(201);
    const license = await res.json();
    expect(license.license_type).toBe('subscription');
    expect(license.name).toBe('Basic Plan');

    await page.request.delete(`${APP_URL}/api/v1/licenses/${license.id}`);
  });

  test('create a perpetual license via API', async ({ page }) => {
    const res = await page.request.post(`${APP_URL}/api/v1/licenses`, {
      data: {
        license_type: 'perpetual',
        name: 'Perpetual License',
        owner_type: 'user',
        owner_id: 1,
        app_ids: [appId],
      },
    });
    expect(res.status()).toBe(201);
    const license = await res.json();
    expect(license.license_type).toBe('perpetual');

    await page.request.delete(`${APP_URL}/api/v1/licenses/${license.id}`);
  });

  test('create a token license via API', async ({ page }) => {
    const res = await page.request.post(`${APP_URL}/api/v1/licenses`, {
      data: {
        license_type: 'token',
        name: 'Token Pack',
        owner_type: 'user',
        owner_id: 1,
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
        owner_type: 'user',
        owner_id: 1,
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
        owner_type: 'user',
        owner_id: 1,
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
        owner_type: 'user',
        owner_id: 1,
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

  test('licenses UI shows list after creation', async ({ page }) => {
    const createRes = await page.request.post(`${APP_URL}/api/v1/licenses`, {
      data: {
        license_type: 'subscription',
        name: 'UI Visible License',
        owner_type: 'user',
        owner_id: 1,
        app_ids: [appId],
        subscription: { seats: 5, start_date: '2024-01-01T00:00:00Z' },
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
