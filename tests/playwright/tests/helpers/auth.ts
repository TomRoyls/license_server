import { Page } from '@playwright/test';

const MOCK_OIDC_URL = process.env.MOCK_OIDC_URL || 'http://localhost:9000';
const APP_URL = process.env.APP_URL || 'http://localhost:8080';

export async function loginAsAdmin(page: Page): Promise<void> {
  await page.goto(`${APP_URL}/#/login`);
  await page.waitForSelector('button:has-text("Login with SSO")');
  await page.click('button:has-text("Login with SSO")');

  await page.waitForURL(/mock-oidc|localhost:9000/);

  const currentUrl = page.url();
  const url = new URL(currentUrl);
  const params = url.searchParams;
  const redirectUri = params.get('redirect_uri') || '';
  const state = params.get('state') || '';
  const codeChallenge = params.get('code_challenge') || '';

  const tokenUrl = new URL(`${MOCK_OIDC_URL}/default/token`);
  const tokenRes = await fetch(tokenUrl.toString(), {
    method: 'POST',
    headers: { 'Content-Type': 'application/x-www-form-urlencoded' },
    body: new URLSearchParams({
      grant_type: 'authorization_code',
      client_id: 'license-server',
      client_secret: 'test-secret',
      code: 'mock-code',
      redirect_uri: redirectUri,
    }).toString(),
  });

  if (!tokenRes.ok) {
    const callbackUrl = new URL('/oauth/callback', APP_URL);
    callbackUrl.searchParams.set('code', 'mock-code');
    callbackUrl.searchParams.set('state', state);
    await page.goto(callbackUrl.toString());
  } else {
    const callbackUrl = new URL('/oauth/callback', APP_URL);
    callbackUrl.searchParams.set('code', 'mock-code');
    callbackUrl.searchParams.set('state', state);
    await page.goto(callbackUrl.toString());
  }

  await page.waitForURL(`${APP_URL}/`);
}

export async function performOAuthLogin(page: Page): Promise<void> {
  await page.goto(`${APP_URL}/#/login`);
  await page.waitForSelector('button:has-text("Login with SSO")', { timeout: 10_000 });

  const [authRequest] = await Promise.all([
    page.waitForRequest(req => req.url().includes('/api/v1/auth/login')),
    page.click('button:has-text("Login with SSO")'),
  ]);

  await page.waitForURL(url => url.toString().includes('mock-oidc') || url.toString().includes(':9000'), {
    timeout: 15_000,
  });

  const authPageUrl = new URL(page.url());
  const state = authPageUrl.searchParams.get('state') || '';

  const callbackUrl = new URL('/oauth/callback', APP_URL);
  callbackUrl.searchParams.set('code', 'mock-auth-code');
  callbackUrl.searchParams.set('state', state);
  await page.goto(callbackUrl.toString());

  await page.waitForURL(`${APP_URL}/`, { timeout: 15_000 });
}
