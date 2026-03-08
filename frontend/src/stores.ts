import { authApi } from './api';
import type { User } from './types';

export const user = $state<User | null>(null);
export const loading = $state(false);
export const error = $state<string | null>(null);

export async function fetchUser() {
  loading = true;
  error = null;
  try {
    user = await authApi.getMe();
  } catch (e) {
    console.error('Failed to fetch user:', e);
    user = null;
  } finally {
    loading = false;
  }
}

export async function logout() {
  try {
    await authApi.logout();
  } catch (e) {
    console.error('Logout failed:', e);
  } finally {
    user = null;
    window.location.hash = '#/login';
  }
}

export function isAdmin() {
  return user?.is_admin ?? false;
}

export function canAccessApps() {
  return isAdmin();
}

export function canAccessLicenses() {
  return isAdmin();
}

export function canAccessGroups(groupId?: number) {
  return isAdmin() || (user?.groups?.some(g => g.id === groupId) ?? false);
}
