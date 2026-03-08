import { authApi } from './api';
import type { User } from './types';

// Svelte 5: module-level reactive state must be wrapped in an object
// to allow mutation across module boundaries
export const authState = $state<{
  user: User | null;
  loading: boolean;
  error: string | null;
}>({
  user: null,
  loading: false,
  error: null,
});

export async function fetchUser() {
  authState.loading = true;
  authState.error = null;
  try {
    authState.user = await authApi.getMe();
  } catch (e) {
    console.error('Failed to fetch user:', e);
    authState.user = null;
  } finally {
    authState.loading = false;
  }
}

export async function logout() {
  try {
    await authApi.logout();
  } catch (e) {
    console.error('Logout failed:', e);
  } finally {
    authState.user = null;
    window.location.hash = '#/login';
  }
}

export function isAdmin() {
  return authState.user?.is_admin ?? false;
}

export function canAccessApps() {
  return isAdmin();
}

export function canAccessLicenses() {
  return isAdmin();
}

export function canAccessGroups(groupId?: number) {
  return isAdmin() || (authState.user?.groups?.some(g => g.id === groupId) ?? false);
}
