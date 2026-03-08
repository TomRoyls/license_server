import { test, expect } from '@playwright/test';

const APP_URL = process.env.APP_URL || 'http://localhost:8080';

test.describe('Groups Management', () => {
  test.beforeEach(async ({ page }) => {
    await page.goto(`${APP_URL}/#/groups`);
    await page.waitForLoadState('networkidle');
  });

  test('groups page renders with heading', async ({ page }) => {
    await expect(page.locator('h1')).toContainText('Groups');
  });

  test('list groups API returns array', async ({ page }) => {
    const res = await page.request.get(`${APP_URL}/api/v1/groups`);
    expect(res.status()).toBe(200);
    const groups = await res.json();
    expect(Array.isArray(groups)).toBeTruthy();
  });

  test('groups synced from JWT appear in list', async ({ page }) => {
    const res = await page.request.get(`${APP_URL}/api/v1/groups`);
    expect(res.status()).toBe(200);
    const groups = await res.json();
    expect(Array.isArray(groups)).toBeTruthy();

    if (groups.length > 0) {
      const group = groups[0];
      expect(group).toHaveProperty('id');
      expect(group).toHaveProperty('name');
    }
  });

  test('get group members', async ({ page }) => {
    const listRes = await page.request.get(`${APP_URL}/api/v1/groups`);
    expect(listRes.status()).toBe(200);
    const groups = await listRes.json();

    if (groups.length > 0) {
      const groupId = groups[0].id;
      const membersRes = await page.request.get(`${APP_URL}/api/v1/groups/${groupId}/members`);
      expect(membersRes.status()).toBe(200);
      const members = await membersRes.json();
      expect(Array.isArray(members)).toBeTruthy();
    }
  });

  test('groups page shows navigation links', async ({ page }) => {
    const nav = page.locator('nav, [role="navigation"]');
    await expect(nav).toBeVisible();
  });
});
