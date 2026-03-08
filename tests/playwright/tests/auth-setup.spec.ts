import { test as setup, expect } from '@playwright/test';
import * as path from 'path';
import * as fs from 'fs';

const APP_URL = process.env.APP_URL || 'http://localhost:8080';
export const AUTH_STATE_FILE = path.join(__dirname, '../.auth/admin.json');

setup('authenticate as admin', async ({ page }) => {
  fs.mkdirSync(path.dirname(AUTH_STATE_FILE), { recursive: true });

  await page.goto(`${APP_URL}/#/login`);
  await page.waitForSelector('button:has-text("Login with SSO")', { timeout: 15_000 });

  await page.click('button:has-text("Login with SSO")');

  await page.waitForURL(
    url => url.toString().includes('/oauth/callback') || url.toString().includes('/#') || url.toString() === `${APP_URL}/`,
    { timeout: 60_000 }
  );

  if (page.url().includes('/oauth/callback')) {
    await page.waitForURL(url => url.toString().includes('/#') || url.toString() === `${APP_URL}/`, { timeout: 15_000 });
  }

  await page.waitForSelector('button:has-text("Logout")', { timeout: 15_000 });

  await page.context().storageState({ path: AUTH_STATE_FILE });
});
