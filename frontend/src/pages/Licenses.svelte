<script lang="ts">
  import { onMount } from 'svelte';
  import { getQueryParam } from '../router';
  import { canAccessLicenses } from '../stores.svelte';
  import { licensesApi, appsApi, groupsApi, ApiError } from '../api';
  import type { License, App, Group, LicenseType, ResetPeriod, LicenseAssignment } from '../types';

  let licenses = $state<License[]>([]);
  let apps = $state<App[]>([]);
  let groups = $state<Group[]>([]);
  let loading = $state(true);
  let error = $state<string | null>(null);

  let showCreateModal = $state(false);
  let showDeleteModal = $state(false);
  let showDeactivateModal = $state(false);
  let showAssignModal = $state(false);
  let deleteTargetId = $state<number | null>(null);
  let deactivateTargetId = $state<number | null>(null);
  let assignTargetId = $state<number | null>(null);

  let saving = $state(false);

  let formData = $state({
    name: '',
    license_type: 'subscription' as LicenseType,
    app_ids: [] as number[],
    seats: 1,
    is_floating: false,
    initial_balance: 0,
    amount: 0,
    reset_period: 'monthly' as ResetPeriod,
  });

  let assignForm = $state({
    owner_type: 'user' as 'user' | 'group',
    owner_id: 0,
    start_date: '',
    end_date: '',
    renew_date: '',
  });

  onMount(async () => {
    if (!canAccessLicenses()) {
      alert('Access denied');
      return;
    }
    await loadData();
  });

  async function loadData() {
    loading = true;
    error = null;
    try {
      const appIdParam = getQueryParam('app_id');
      const appId = appIdParam ? parseInt(appIdParam, 10) : undefined;
      [licenses, apps, groups] = await Promise.all([
        licensesApi.list(appId),
        appsApi.list(),
        groupsApi.list(),
      ]);
    } catch (e) {
      if (e instanceof ApiError) {
        error = e.message;
      } else {
        error = 'Failed to load data';
      }
    } finally {
      loading = false;
    }
  }

  function toggleApp(appId: number) {
    if (formData.app_ids.includes(appId)) {
      formData.app_ids = formData.app_ids.filter(id => id !== appId);
    } else {
      formData.app_ids = [...formData.app_ids, appId];
    }
  }

  function openCreateModal() {
    formData = {
      name: '',
      license_type: 'subscription',
      app_ids: [],
      seats: 1,
      is_floating: false,
      initial_balance: 0,
      amount: 0,
      reset_period: 'monthly',
    };
    showCreateModal = true;
  }

  async function createLicense() {
    if (formData.app_ids.length === 0) {
      alert('Please select at least one app');
      return;
    }
    saving = true;
    try {
      const payload: Record<string, unknown> = {
        name: formData.name,
        license_type: formData.license_type,
        app_ids: formData.app_ids,
      };

      if (formData.license_type === 'subscription' || formData.license_type === 'perpetual' || formData.license_type === 'addon') {
        payload.subscription = {
          seats: formData.seats,
          is_floating: formData.is_floating,
        };
      } else if (formData.license_type === 'token') {
        payload.initial_balance = formData.initial_balance;
      } else if (formData.license_type === 'free_quota') {
        payload.amount = formData.amount;
        payload.reset_period = formData.reset_period;
      }

      await licensesApi.create(payload as Parameters<typeof licensesApi.create>[0]);
      showCreateModal = false;
      await loadData();
    } catch (e) {
      alert('Failed to create license: ' + (e instanceof Error ? e.message : 'Unknown error'));
    } finally {
      saving = false;
    }
  }

  async function deactivateLicense(id: number) {
    saving = true;
    try {
      await licensesApi.deactivate(id);
      showDeactivateModal = false;
      deactivateTargetId = null;
      await loadData();
    } catch (e) {
      alert('Failed to deactivate license: ' + (e instanceof Error ? e.message : 'Unknown error'));
    } finally {
      saving = false;
    }
  }

  async function deleteLicense(id: number) {
    saving = true;
    try {
      await licensesApi.delete(id);
      showDeleteModal = false;
      deleteTargetId = null;
      await loadData();
    } catch (e) {
      alert('Failed to delete license: ' + (e instanceof Error ? e.message : 'Unknown error'));
    } finally {
      saving = false;
    }
  }

  function openAssignModal(licenseId: number) {
    assignTargetId = licenseId;
    assignForm = { owner_type: 'user', owner_id: 0, start_date: '', end_date: '', renew_date: '' };
    showAssignModal = true;
  }

  async function createAssignment() {
    if (!assignTargetId || assignForm.owner_id === 0) {
      alert('Please provide an owner ID');
      return;
    }
    saving = true;
    try {
      const assignPayload: Parameters<typeof licensesApi.assign>[1] = {
        owner_type: assignForm.owner_type,
        owner_id: assignForm.owner_id,
      };
      if (assignForm.start_date) assignPayload.start_date = assignForm.start_date + 'T00:00:00Z';
      if (assignForm.end_date)   assignPayload.end_date   = assignForm.end_date   + 'T00:00:00Z';
      if (assignForm.renew_date) assignPayload.renew_date = assignForm.renew_date + 'T00:00:00Z';
      await licensesApi.assign(assignTargetId, assignPayload);
      showAssignModal = false;
      assignTargetId = null;
      await loadData();
    } catch (e) {
      alert('Failed to assign: ' + (e instanceof Error ? e.message : 'Unknown error'));
    } finally {
      saving = false;
    }
  }

  async function removeAssignment(licenseId: number, assignmentId: number) {
    try {
      await licensesApi.unassign(licenseId, assignmentId);
      await loadData();
    } catch (e) {
      alert('Failed to remove assignment: ' + (e instanceof Error ? e.message : 'Unknown error'));
    }
  }

  function getLicenseTypeLabel(type: string) {
    const labels: Record<string, string> = {
      subscription: 'Subscription',
      perpetual: 'Perpetual',
      addon: 'Add-on',
      token: 'Token',
      free_quota: 'Free Quota',
    };
    return labels[type] || type;
  }

  function getAssignmentLabel(a: LicenseAssignment) {
    if (a.owner_type === 'group') {
      const g = groups.find(gr => gr.id === a.owner_id);
      return g ? `Group: ${g.name}` : `Group #${a.owner_id}`;
    }
    return `User #${a.owner_id}`;
  }
</script>

<div class="licenses-page">
  <div class="header">
    <h1>Licenses</h1>
    <button onclick={openCreateModal}>Create License</button>
  </div>

  {#if error}
    <div class="error">{error}</div>
  {/if}

  {#if loading}
    <p>Loading...</p>
  {:else}
    <div class="license-list">
      {#each licenses as license}
        <div class="license-card">
          <div class="license-info">
            <div class="license-header">
              <h3>{license.name}</h3>
              {#if !license.active}
                <span class="badge inactive">Inactive</span>
              {/if}
            </div>
            <p class="type">{getLicenseTypeLabel(license.license_type)}</p>
            {#if license.subscription}
              <p class="detail">Seats: {license.subscription.seats}{license.subscription.is_floating ? ' (floating)' : ''}</p>
            {/if}
            {#if license.token_pool}
              <p class="detail">Balance: {license.token_pool.current_balance} / {license.token_pool.initial_balance}</p>
            {/if}
            {#if license.free_quota}
              <p class="detail">Quota: {license.free_quota.amount} ({license.free_quota.reset_period})</p>
            {/if}
            <div class="apps">
              {#each license.apps as app}
                <span class="app-tag">{app.name}</span>
              {/each}
            </div>

            <div class="assignments-section">
              <div class="assignments-header">
                <span class="assignments-label">Assigned to:</span>
                <button class="assign-btn" onclick={() => openAssignModal(license.id)}>+ Add</button>
              </div>
              {#if license.assignments && license.assignments.length > 0}
                <div class="assignment-list">
                  {#each license.assignments as assignment}
                    <span class="assignment-tag">
                      {getAssignmentLabel(assignment)}
                      <button class="remove-btn" onclick={() => removeAssignment(license.id, assignment.id)}>×</button>
                    </span>
                  {/each}
                </div>
              {:else}
                <p class="no-assignments">No assignments yet</p>
              {/if}
            </div>
          </div>
          <div class="license-actions">
            <button onclick={() => { deactivateTargetId = license.id; showDeactivateModal = true; }} disabled={!license.active}>Deactivate</button>
            <button onclick={() => { deleteTargetId = license.id; showDeleteModal = true; }} class="danger">Delete</button>
          </div>
        </div>
      {/each}
    </div>
  {/if}
</div>

{#if showCreateModal}
  <div class="modal-backdrop">
    <div class="modal">
      <h2>Create License</h2>
      <form onsubmit={(e) => { e.preventDefault(); createLicense(); }}>
        <div class="form-group">
          <label>Name</label>
          <input type="text" bind:value={formData.name} required />
        </div>
        <div class="form-group">
          <label>License Type</label>
          <select bind:value={formData.license_type}>
            <option value="subscription">Subscription</option>
            <option value="perpetual">Perpetual</option>
            <option value="addon">Add-on</option>
            <option value="token">Token</option>
            <option value="free_quota">Free Quota</option>
          </select>
        </div>
        <div class="form-group">
          <label>Apps</label>
          <div class="app-select">
            {#each apps as app}
              <label class="checkbox-label">
                <input type="checkbox" checked={formData.app_ids.includes(app.id)} onchange={() => toggleApp(app.id)} />
                {app.name}
              </label>
            {/each}
          </div>
        </div>

        {#if formData.license_type === 'subscription' || formData.license_type === 'perpetual' || formData.license_type === 'addon'}
          <div class="form-section">
            <h4>Subscription Details</h4>
            <div class="form-group">
              <label>Seats</label>
              <input type="number" bind:value={formData.seats} min="1" />
            </div>
            <div class="form-group">
              <label>
                <input type="checkbox" bind:checked={formData.is_floating} />
                Floating License
              </label>
            </div>
          </div>
        {/if}

        {#if formData.license_type === 'token'}
          <div class="form-section">
            <h4>Token Details</h4>
            <div class="form-group">
              <label>Initial Balance</label>
              <input type="number" bind:value={formData.initial_balance} min="0" />
            </div>
          </div>
        {/if}

        {#if formData.license_type === 'free_quota'}
          <div class="form-section">
            <h4>Free Quota Details</h4>
            <div class="form-group">
              <label>Amount</label>
              <input type="number" bind:value={formData.amount} min="0" />
            </div>
            <div class="form-group">
              <label>Reset Period</label>
              <select bind:value={formData.reset_period}>
                <option value="monthly">Monthly</option>
                <option value="annually">Annually</option>
                <option value="never">Never</option>
              </select>
            </div>
          </div>
        {/if}

        <div class="form-actions">
          <button type="button" onclick={() => showCreateModal = false} disabled={saving}>Cancel</button>
          <button type="submit" disabled={saving}>{saving ? 'Creating...' : 'Create'}</button>
        </div>
      </form>
    </div>
  </div>
{/if}

{#if showAssignModal}
  <div class="modal-backdrop">
    <div class="modal modal-small">
      <h2>Add Assignment</h2>
      <form onsubmit={(e) => { e.preventDefault(); createAssignment(); }}>
        <div class="form-group">
          <label>Owner Type</label>
          <select bind:value={assignForm.owner_type}>
            <option value="user">User</option>
            <option value="group">Group</option>
          </select>
        </div>
        {#if assignForm.owner_type === 'group'}
          <div class="form-group">
            <label>Group</label>
            <select bind:value={assignForm.owner_id}>
              <option value={0} disabled>Select a group</option>
              {#each groups as group}
                <option value={group.id}>{group.name}</option>
              {/each}
            </select>
          </div>
        {:else}
          <div class="form-group">
            <label>User ID</label>
            <input type="number" bind:value={assignForm.owner_id} min="1" required />
          </div>
        {/if}
        {#if assignTargetId && licenses.find(l => l.id === assignTargetId)?.license_type !== 'token' && licenses.find(l => l.id === assignTargetId)?.license_type !== 'free_quota'}
          <div class="form-group">
            <label>Start Date</label>
            <input type="date" bind:value={assignForm.start_date} />
          </div>
          <div class="form-group">
            <label>End Date</label>
            <input type="date" bind:value={assignForm.end_date} />
          </div>
          <div class="form-group">
            <label>Renew Date</label>
            <input type="date" bind:value={assignForm.renew_date} />
          </div>
        {/if}
        <div class="form-actions">
          <button type="button" onclick={() => showAssignModal = false} disabled={saving}>Cancel</button>
          <button type="submit" disabled={saving}>{saving ? 'Assigning...' : 'Assign'}</button>
        </div>
      </form>
    </div>
  </div>
{/if}

{#if showDeactivateModal}
  <div class="modal-backdrop">
    <div class="modal modal-small">
      <h2>Confirm Deactivate</h2>
      <p>Are you sure you want to deactivate this license? The license will be marked as inactive.</p>
      <div class="form-actions">
        <button onclick={() => showDeactivateModal = false} disabled={saving}>Cancel</button>
        <button onclick={() => deactivateLicense(deactivateTargetId || 0)} disabled={saving}>{saving ? 'Deactivating...' : 'Deactivate'}</button>
      </div>
    </div>
  </div>
{/if}

{#if showDeleteModal}
  <div class="modal-backdrop">
    <div class="modal modal-small">
      <h2>Confirm Delete</h2>
      <p>Are you sure you want to delete this license? This action cannot be undone.</p>
      <div class="form-actions">
        <button onclick={() => showDeleteModal = false} disabled={saving}>Cancel</button>
        <button onclick={() => deleteLicense(deleteTargetId || 0)} disabled={saving} class="danger">{saving ? 'Deleting...' : 'Delete'}</button>
      </div>
    </div>
  </div>
{/if}

<style>
  .licenses-page {
    max-width: 1200px;
    margin: 0 auto;
  }

  .header {
    display: flex;
    justify-content: space-between;
    align-items: center;
    margin-bottom: 1.5rem;
  }

  .header h1 {
    margin: 0;
  }

  .error {
    padding: 1rem;
    background: var(--danger);
    color: var(--danger-foreground);
    border-radius: 0.25rem;
    margin-bottom: 1rem;
  }

  .license-list {
    display: grid;
    grid-template-columns: repeat(auto-fill, minmax(380px, 1fr));
    gap: 1rem;
  }

  .license-card {
    padding: 1.5rem;
    border-radius: 0.5rem;
    background: var(--card);
    border: 1px solid var(--muted);
    display: flex;
    flex-direction: column;
  }

  .license-info {
    flex: 1;
  }

  .license-header {
    display: flex;
    align-items: center;
    gap: 0.5rem;
    margin-bottom: 0.25rem;
  }

  .license-header h3 {
    margin: 0;
  }

  .type {
    color: var(--muted-foreground);
    margin: 0 0 0.25rem 0;
    font-size: 0.875rem;
  }

  .detail {
    color: var(--muted-foreground);
    margin: 0 0 0.25rem 0;
    font-size: 0.875rem;
  }

  .apps {
    display: flex;
    flex-wrap: wrap;
    gap: 0.25rem;
    margin-bottom: 0.75rem;
  }

  .app-tag {
    background: var(--muted);
    padding: 0.125rem 0.5rem;
    border-radius: 0.25rem;
    font-size: 0.75rem;
  }

  .assignments-section {
    border-top: 1px solid var(--muted);
    padding-top: 0.75rem;
    margin-top: 0.75rem;
  }

  .assignments-header {
    display: flex;
    align-items: center;
    justify-content: space-between;
    margin-bottom: 0.5rem;
  }

  .assignments-label {
    font-size: 0.875rem;
    font-weight: 500;
    color: var(--muted-foreground);
  }

  .assign-btn {
    font-size: 0.75rem;
    padding: 0.125rem 0.5rem;
    background: var(--primary);
    color: var(--primary-foreground);
    border: none;
    border-radius: 0.25rem;
    cursor: pointer;
  }

  .assign-btn:hover {
    opacity: 0.85;
  }

  .assignment-list {
    display: flex;
    flex-wrap: wrap;
    gap: 0.375rem;
  }

  .assignment-tag {
    display: inline-flex;
    align-items: center;
    gap: 0.25rem;
    background: var(--accent);
    color: var(--accent-foreground);
    padding: 0.125rem 0.375rem 0.125rem 0.5rem;
    border-radius: 0.25rem;
    font-size: 0.8rem;
  }

  .remove-btn {
    background: none;
    border: none;
    color: inherit;
    cursor: pointer;
    font-size: 1rem;
    line-height: 1;
    padding: 0;
    opacity: 0.6;
  }

  .remove-btn:hover {
    opacity: 1;
  }

  .no-assignments {
    color: var(--muted-foreground);
    font-size: 0.8rem;
    margin: 0;
    font-style: italic;
  }

  .badge {
    display: inline-block;
    padding: 0.125rem 0.375rem;
    border-radius: 0.25rem;
    font-size: 0.75rem;
  }

  .badge.inactive {
    background: var(--warning);
    color: var(--warning-foreground);
  }

  .license-actions {
    display: flex;
    gap: 0.5rem;
    margin-top: 1rem;
    padding-top: 1rem;
    border-top: 1px solid var(--muted);
  }

  .modal-backdrop {
    position: fixed;
    inset: 0;
    background: rgba(0, 0, 0, 0.5);
    display: flex;
    justify-content: center;
    align-items: center;
    z-index: 1000;
    overflow-y: auto;
  }

  .modal {
    background: var(--card);
    padding: 1.5rem;
    border-radius: 0.5rem;
    max-width: 600px;
    width: 90%;
    max-height: 90vh;
    overflow-y: auto;
  }

  .modal-small {
    max-width: 400px;
  }

  .modal h2 {
    margin: 0 0 1rem 0;
  }

  .form-group {
    margin-bottom: 1rem;
  }

  .form-group label {
    display: block;
    margin-bottom: 0.25rem;
    font-weight: 500;
  }

  .form-group input,
  .form-group select {
    width: 100%;
    padding: 0.5rem;
    border: 1px solid var(--muted);
    border-radius: 0.25rem;
    font-family: inherit;
  }

  .form-section {
    margin: 1.5rem 0;
    padding: 1rem;
    background: var(--faint);
    border-radius: 0.25rem;
  }

  .form-section h4 {
    margin: 0 0 1rem 0;
  }

  .app-select {
    display: flex;
    flex-direction: column;
    gap: 0.5rem;
    max-height: 200px;
    overflow-y: auto;
    padding: 0.5rem;
    border: 1px solid var(--muted);
    border-radius: 0.25rem;
  }

  .checkbox-label {
    display: flex;
    align-items: center;
    gap: 0.5rem;
    font-weight: normal;
  }

  .form-actions {
    display: flex;
    gap: 0.5rem;
    justify-content: flex-end;
    margin-top: 1.5rem;
  }

  .danger {
    background: var(--danger);
    color: var(--danger-foreground);
  }
</style>
