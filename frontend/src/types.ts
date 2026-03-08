// Type definitions for the API

export interface User {
  id: number;
  external_id: string;
  email: string;
  name: string;
  is_admin: boolean;
  groups?: Group[];
}

export interface Group {
  id: number;
  external_id: string;
  name: string;
}

export interface App {
  id: number;
  slug: string;
  name: string;
  description?: string;
  created_at: string;
  updated_at: string;
}

export type LicenseType = 'subscription' | 'perpetual' | 'addon' | 'token' | 'free_quota';
export type OwnerType = 'user' | 'group';
export type ResetPeriod = 'monthly' | 'annually' | 'never';

export interface License {
  id: number;
  name: string;
  license_type: LicenseType;
  owner_type: OwnerType;
  owner_id: number;
  apps: App[];
  created_at: string;
  updated_at: string;
  active: boolean;

  // Subscription-specific
  start_date?: string;
  end_date?: string;
  seats?: number;
  is_floating?: boolean;

  // Token-specific
  balance?: number;

  // Free quota-specific
  amount?: number;
  reset_period?: ResetPeriod;
  last_reset?: string;
}

// API Request/Response types
export interface LoginResponse {
  redirect_url: string;
}

export interface CreateAppRequest {
  slug: string;
  name: string;
  description?: string;
}

export interface UpdateAppRequest {
  slug?: string;
  name?: string;
  description?: string;
}

export interface CreateLicenseRequest {
  name: string;
  license_type: LicenseType;
  owner_type: OwnerType;
  owner_id: number;
  app_ids: number[];

  // Subscription
  start_date?: string;
  end_date?: string;
  seats?: number;
  is_floating?: boolean;

  // Token
  initial_balance?: number;

  // Free quota
  amount?: number;
  reset_period?: ResetPeriod;
}

export interface CreateGroupRequest {
  external_id: string;
  name: string;
}

export interface AssignLicenseRequest {
  license_id: number;
}
