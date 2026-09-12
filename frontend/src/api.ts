import type {
  User,
  App,
  License,
  LicenseAssignment,
  Group,
  GroupMember,
  LoginResponse,
  CreateAppRequest,
  UpdateAppRequest,
  CreateLicenseRequest,
  CreateAssignmentRequest,
  CreateGroupRequest,
  AssignLicenseRequest,
} from './types';

const API_BASE = '/api/v1';

export class ApiError extends Error {
  constructor(public status: number, message: string) {
    super(message);
    this.name = 'ApiError';
  }
}

async function request<T>(
  endpoint: string,
  options: RequestInit = {}
): Promise<T> {
  const url = `${API_BASE}${endpoint}`;
  const response = await fetch(url, {
    ...options,
    credentials: 'include',
    headers: {
      'Content-Type': 'application/json',
      ...options.headers,
    },
  });

  if (response.status === 401) {
    // Redirect to login on 401
    window.location.hash = '#/login';
    throw new ApiError(401, 'Unauthorized');
  }

  if (!response.ok) {
    let message = 'Request failed';
    try {
      const body = await response.json();
      message = body.error || body.message || message;
    } catch {
      // Response wasn't JSON, use default message
    }
    throw new ApiError(response.status, message);
  }

  if (response.status === 204 || response.headers.get('content-length') === '0') {
    return undefined as T;
  }

  return response.json();
}

// Auth endpoints
export const authApi = {
  getLoginUrl: () => request<LoginResponse>('/auth/login'),
  logout: () => request<void>('/auth/logout', { method: 'POST' }),
  getMe: () => request<User>('/auth/me'),
};

// Apps endpoints
export const appsApi = {
  list: () => request<App[]>('/apps'),
  get: (id: number) => request<App>(`/apps/${id}`),
  create: (data: CreateAppRequest) =>
    request<App>('/apps', { method: 'POST', body: JSON.stringify(data) }),
  update: (id: number, data: UpdateAppRequest) =>
    request<App>(`/apps/${id}`, { method: 'PUT', body: JSON.stringify(data) }),
  delete: (id: number) => request<void>(`/apps/${id}`, { method: 'DELETE' }),
};

// Licenses endpoints
export const licensesApi = {
  list: (appId?: number) => {
    const params = appId ? `?app_id=${appId}` : '';
    return request<License[]>(`/licenses${params}`);
  },
  get: (id: number) => request<License>(`/licenses/${id}`),
  create: (data: CreateLicenseRequest) =>
    request<License>('/licenses', { method: 'POST', body: JSON.stringify(data) }),
  deactivate: (id: number) =>
    request<void>(`/licenses/${id}/deactivate`, { method: 'POST' }),
  delete: (id: number) =>
    request<void>(`/licenses/${id}`, { method: 'DELETE' }),
  listAssignments: (id: number) =>
    request<LicenseAssignment[]>(`/licenses/${id}/assignments`),
  assign: (id: number, data: CreateAssignmentRequest) =>
    request<LicenseAssignment>(`/licenses/${id}/assignments`, { method: 'POST', body: JSON.stringify(data) }),
  unassign: (licenseId: number, assignmentId: number) =>
    request<void>(`/licenses/${licenseId}/assignments/${assignmentId}`, { method: 'DELETE' }),
};

// Groups endpoints
export const groupsApi = {
  list: () => request<Group[]>('/groups'),
  get: (id: number) => request<Group>(`/groups/${id}`),
  create: (data: CreateGroupRequest) =>
    request<Group>('/groups', { method: 'POST', body: JSON.stringify(data) }),
  getMembers: (id: number) => request<GroupMember[]>(`/groups/${id}/members`),
  assignLicense: (id: number, data: AssignLicenseRequest) =>
    request<void>(`/groups/${id}/licenses`, { method: 'POST', body: JSON.stringify(data) }),
  delete: (id: number) =>
    request<void>(`/groups/${id}`, { method: 'DELETE' }),
};
