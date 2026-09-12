// Type definitions for the API

export interface User {
  id: number;
  user_id: number;
  external_id: string;
  email: string | null;
  name: string | null;
  is_admin: boolean;
  groups: string[];
}

export interface GroupMember {
  id: number;
  external_id: string;
  name: string | null;
  email: string | null;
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
export type ResetPeriod = 'monthly' | 'yearly' | 'never';

export interface LicenseAssignment {
  id: number;
  license_id: number;
  owner_type: OwnerType;
  owner_id: number;
  start_date: string | null;
  end_date: string | null;
  renew_date: string | null;
  assigned_at: string;
}

export interface License {
  id: number;
  name: string;
  license_type: LicenseType;
  apps: App[];
  app_ids: number[];
  created_at: string;
  active: boolean;
  assignments: LicenseAssignment[];

  subscription?: {
    seats: number;
    is_floating: boolean;
  };

  token_pool?: {
    initial_balance: number;
    current_balance: number;
  };

  free_quota?: {
    amount: number;
    reset_period: ResetPeriod;
  };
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
  app_ids: number[];

  subscription?: {
    seats?: number;
    is_floating?: boolean;
  };

  initial_balance?: number;

  amount?: number;
  reset_period?: ResetPeriod;
}

export interface CreateAssignmentRequest {
  owner_type: OwnerType;
  owner_id: number;
  start_date?: string;
  end_date?: string;
  renew_date?: string;
}

export interface CreateGroupRequest {
  external_id: string;
  name: string;
}

export interface AssignLicenseRequest {
  license_id: number;
}
