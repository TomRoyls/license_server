import { defineConfig, devices } from '@playwright/test';
import * as path from 'path';

const AUTH_STATE_FILE = path.join(__dirname, '.auth/admin.json');

export default defineConfig({
  testDir: './tests',
  fullyParallel: false,
  forbidOnly: !!process.env.CI,
  retries: process.env.CI ? 2 : 0,
  workers: 1,
  reporter: [['list'], ['html', { open: 'never' }]],

  use: {
    baseURL: process.env.APP_URL || 'http://localhost:8080',
    trace: 'on-first-retry',
    screenshot: 'only-on-failure',
    video: 'on-first-retry',
  },

  projects: [
    {
      name: 'setup',
      testMatch: '**/auth-setup.spec.ts',
    },
    {
      name: 'chromium',
      use: {
        ...devices['Desktop Chrome'],
        storageState: AUTH_STATE_FILE,
      },
      dependencies: ['setup'],
      testIgnore: '**/auth-setup.spec.ts',
    },
  ],

  globalSetup: './global-setup.ts',
});
