import { test, expect } from '@playwright/test';

const APP_URL = process.env.APP_URL || 'http://localhost:8080';

test.describe('Apps Management', () => {
  test.beforeEach(async ({ page }) => {
    await page.goto(`${APP_URL}/#/apps`);
    await page.waitForLoadState('networkidle');
  });

  test('apps page renders with heading', async ({ page }) => {
    await expect(page.locator('h1')).toContainText('Apps');
    await expect(page.locator('button:has-text("Create App")')).toBeVisible();
  });

  test('create a new app', async ({ page }) => {
    const slug = `test-app-${Date.now()}`;
    const name = `Test App ${Date.now()}`;

    await page.click('button:has-text("Create App")');
    await expect(page.locator('h2:has-text("Create App")')).toBeVisible();

    const modal = page.locator('.modal');
    await modal.locator('input[type="text"]').nth(0).fill(slug);
    await modal.locator('input[type="text"]').nth(1).fill(name);
    await modal.locator('textarea').fill('Test description');

    await modal.locator('button[type="submit"]').click();

    await page.waitForSelector(`text=${name}`, { timeout: 10_000 });
    await expect(page.locator(`text=${name}`)).toBeVisible();
    await expect(page.locator(`text=${slug}`)).toBeVisible();
  });

  test('edit an existing app', async ({ page }) => {
    const slug = `edit-test-${Date.now()}`;
    const originalName = `Edit Test ${Date.now()}`;
    const updatedName = `Updated App ${Date.now()}`;

    const createRes = await page.request.post(`${APP_URL}/api/v1/apps`, {
      data: { slug, name: originalName, description: 'To be edited' },
    });
    expect(createRes.status()).toBe(201);
    const created = await createRes.json();

    await page.reload();
    await page.waitForSelector(`text=${originalName}`);

    const card = page.locator(`.app-card:has-text("${originalName}")`);
    await card.locator('button:has-text("Edit")').click();

    await expect(page.locator('h2:has-text("Edit App")')).toBeVisible();

    const modal = page.locator('.modal');
    const nameInput = modal.locator('input[type="text"]').nth(1);
    await nameInput.fill(updatedName);

    await modal.locator('button[type="submit"]').click();

    await page.waitForSelector(`text=${updatedName}`, { timeout: 10_000 });
    await expect(page.locator(`text=${updatedName}`)).toBeVisible();

    await page.request.delete(`${APP_URL}/api/v1/apps/${created.id}`);
  });

  test('delete an app', async ({ page }) => {
    const slug = `delete-test-${Date.now()}`;
    const name = `Delete Test ${Date.now()}`;

    page.on('dialog', dialog => dialog.dismiss());

    const createRes = await page.request.post(`${APP_URL}/api/v1/apps`, {
      data: { slug, name, description: 'To be deleted' },
    });
    expect(createRes.status()).toBe(201);
    const created = await createRes.json();

    await page.reload();
    await page.waitForSelector(`text=${name}`);

    const card = page.locator(`.app-card:has-text("${name}")`);
    await card.locator('button:has-text("Delete")').click();

    const confirmModal = page.locator('.modal');
    await expect(confirmModal.locator('h2:has-text("Confirm Delete")')).toBeVisible();

    const deleteBtn = confirmModal.locator('button.danger');
    await expect(deleteBtn).toBeVisible();
    await deleteBtn.click();

    await page.waitForResponse(
      resp => resp.url().includes(`/api/v1/apps/${created.id}`) && resp.request().method() === 'DELETE',
      { timeout: 10_000 }
    );

    await expect(page.locator(`text=${name}`)).not.toBeVisible({ timeout: 10_000 });
  });

  test('apps list API returns correct data', async ({ page }) => {
    const slug = `api-test-${Date.now()}`;
    const name = `API Test App ${Date.now()}`;

    const createRes = await page.request.post(`${APP_URL}/api/v1/apps`, {
      data: { slug, name },
    });
    expect(createRes.status()).toBe(201);
    const created = await createRes.json();

    const listRes = await page.request.get(`${APP_URL}/api/v1/apps`);
    expect(listRes.status()).toBe(200);
    const apps = await listRes.json();
    expect(Array.isArray(apps)).toBeTruthy();
    const found = apps.find((a: { slug: string }) => a.slug === slug);
    expect(found).toBeTruthy();
    expect(found.name).toBe(name);

    await page.request.delete(`${APP_URL}/api/v1/apps/${created.id}`);
  });
});
