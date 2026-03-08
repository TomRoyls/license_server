import { chromium } from '@playwright/test';

const APP_URL = process.env.APP_URL || 'http://localhost:8080';
const MOCK_OIDC_URL = process.env.MOCK_OIDC_URL || 'http://localhost:9000';

async function waitForService(url: string, maxWaitMs = 60_000): Promise<void> {
  const deadline = Date.now() + maxWaitMs;
  while (Date.now() < deadline) {
    try {
      const res = await fetch(url, { signal: AbortSignal.timeout(3000) });
      if (res.ok || res.status < 500) return;
    } catch {
    }
    await new Promise(r => setTimeout(r, 1000));
  }
  throw new Error(`Service at ${url} did not become ready within ${maxWaitMs}ms`);
}

export default async function globalSetup() {
  await Promise.all([
    waitForService(`${MOCK_OIDC_URL}/default/.well-known/openid-configuration`),
    waitForService(`${APP_URL}/`),
  ]);
}
