import { test, expect } from '@playwright/test';

const APP_URL = process.env.APP_URL || 'http://localhost:8080';

test.describe('Authentication', () => {
  test('login page renders', async ({ page }) => {
    await page.goto(`${APP_URL}/#/login`);
    await expect(page.locator('h1')).toContainText('License Server');
    await expect(page.locator('button:has-text("Login with SSO")')).toBeVisible();
  });

  test('full OAuth login flow', async ({ browser }) => {
    const ctx = await browser.newContext({ storageState: undefined });
    const page = await ctx.newPage();

    await page.goto(`${APP_URL}/#/login`);
    await page.waitForSelector('button:has-text("Login with SSO")');
    await page.click('button:has-text("Login with SSO")');

    await page.waitForURL(
      url => !url.toString().includes('/login') && !url.toString().includes('9000'),
      { timeout: 30_000 }
    );

    const finalUrl = page.url();
    const isOnDashboard = !finalUrl.includes('/login') && finalUrl.includes('localhost:8080');
    expect(isOnDashboard).toBeTruthy();

    await ctx.close();
  });

  test('unauthenticated API returns 401', async ({ browser }) => {
    const freshCtx = await browser.newContext({ storageState: undefined });
    const response = await freshCtx.request.get(`${APP_URL}/api/v1/apps`);
    expect(response.status()).toBe(401);
    await freshCtx.close();
  });

  test('login redirects back to dashboard after OAuth', async ({ page }) => {
    await page.goto(`${APP_URL}/#/login`);
    await page.waitForSelector('button:has-text("Login with SSO")', { timeout: 10_000 });
    await page.click('button:has-text("Login with SSO")');

    await page.waitForURL(url => !url.toString().includes('/#/login'), { timeout: 20_000 });

    const url = page.url();
    const hasNavigatedAway = !url.includes('/#/login');
    expect(hasNavigatedAway).toBeTruthy();
  });
});
