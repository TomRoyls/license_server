<script lang="ts">
  import { onMount } from 'svelte';
  import { canAccessGroups } from '../stores.svelte';
  import { groupsApi, licensesApi, ApiError } from '../api';
  import type { Group, License, GroupMember } from '../types';

  let groups = $state<Group[]>([]);
  let loading = $state(true);
  let error = $state<string | null>(null);

  let showCreateModal = $state(false);
  let showDeleteModal = $state(false);
  let showMembersModal = $state(false);
  let showAssignLicenseModal = $state(false);
  let selectedGroup = $state<Group | null>(null);
  let deleteTargetId = $state<number | null>(null);
  let members = $state<GroupMember[]>([]);
  let availableLicenses = $state<License[]>([]);

  let formData = $state({ external_id: '', name: '' });
  let selectedLicenseId = $state<number | null>(null);
  let saving = $state(false);
  let membersLoading = $state(false);

  onMount(async () => {
    if (!canAccessGroups()) {
      alert('Access denied');
      return;
    }
    await loadGroups();
  });

  async function loadGroups() {
    loading = true;
    error = null;
    try {
      groups = await groupsApi.list();
    } catch (e) {
      if (e instanceof ApiError) {
        error = e.message;
      } else {
        error = 'Failed to load groups';
      }
    } finally {
      loading = false;
    }
  }

  function openCreateModal() {
    formData = { external_id: '', name: '' };
    showCreateModal = true;
  }

  function openDeleteModal(id: number) {
    deleteTargetId = id;
    showDeleteModal = true;
  }

  async function createGroup() {
    saving = true;
    try {
      await groupsApi.create(formData);
      showCreateModal = false;
      await loadGroups();
    } catch (e) {
      alert('Failed to create group: ' + (e instanceof Error ? e.message : 'Unknown error'));
    } finally {
      saving = false;
    }
  }

  async function deleteGroup() {
    if (!deleteTargetId) return;
    saving = true;
    try {
      await groupsApi.delete(deleteTargetId);
      showDeleteModal = false;
      deleteTargetId = null;
      await loadGroups();
    } catch (e) {
      alert('Failed to delete group: ' + (e instanceof Error ? e.message : 'Unknown error'));
    } finally {
      saving = false;
    }
  }

  async function viewMembers(group: Group) {
    selectedGroup = group;
    showMembersModal = true;
    membersLoading = true;
    try {
      members = await groupsApi.getMembers(group.id);
    } catch (e) {
      alert('Failed to load members: ' + (e instanceof Error ? e.message : 'Unknown error'));
    } finally {
      membersLoading = false;
    }
  }

  async function openAssignLicenseModal(group: Group) {
    selectedGroup = group;
    selectedLicenseId = null;
    showAssignLicenseModal = true;
    try {
      availableLicenses = await licensesApi.list();
    } catch (e) {
      alert('Failed to load licenses: ' + (e instanceof Error ? e.message : 'Unknown error'));
    }
  }

  async function assignLicense() {
    if (!selectedGroup || !selectedLicenseId) return;
    saving = true;
    try {
      await groupsApi.assignLicense(selectedGroup.id, { license_id: selectedLicenseId });
      showAssignLicenseModal = false;
      selectedGroup = null;
      selectedLicenseId = null;
      alert('License assigned successfully');
    } catch (e) {
      alert('Failed to assign license: ' + (e instanceof Error ? e.message : 'Unknown error'));
    } finally {
      saving = false;
    }
  }
</script>

<div class="groups-page">
  <div class="header">
    <h1>Groups</h1>
    <button onclick={openCreateModal}>Create Group</button>
  </div>

  {#if error}
    <div class="error">{error}</div>
  {/if}

  {#if loading}
    <p>Loading...</p>
  {:else}
    <div class="group-list">
      {#each groups as group}
        <div class="group-card">
          <div class="group-info">
            <h3>{group.name}</h3>
            <p class="external-id">{group.external_id}</p>
          </div>
          <div class="group-actions">
            <button onclick={() => viewMembers(group)}>Members</button>
            <button onclick={() => openAssignLicenseModal(group)}>Assign License</button>
            <button onclick={() => openDeleteModal(group.id)} class="danger">Delete</button>
          </div>
        </div>
      {/each}
    </div>
  {/if}
</div>

{#if showCreateModal}
  <div class="modal-backdrop">
    <div class="modal">
      <h2>Create Group</h2>
      <form onsubmit={(e) => { e.preventDefault(); createGroup(); }}>
        <div class="form-group">
          <label>External ID</label>
          <input type="text" bind:value={formData.external_id} required />
        </div>
        <div class="form-group">
          <label>Name</label>
          <input type="text" bind:value={formData.name} required />
        </div>
        <div class="form-actions">
          <button type="button" onclick={() => showCreateModal = false} disabled={saving}>Cancel</button>
          <button type="submit" disabled={saving}>{saving ? 'Creating...' : 'Create'}</button>
        </div>
      </form>
    </div>
  </div>
{/if}

{#if showMembersModal}
  <div class="modal-backdrop">
    <div class="modal">
      <h2>Group Members</h2>
      {#if selectedGroup}
        <h3>{selectedGroup.name}</h3>
      {/if}
      {#if membersLoading}
        <p>Loading members...</p>
      {:else if members.length === 0}
        <p>No members found</p>
      {:else}
        <ul class="members-list">
          {#each members as member}
            <li>
              <strong>{member.name ?? member.external_id}</strong> ({member.email ?? '—'})
            </li>
          {/each}
        </ul>
      {/if}
      <div class="form-actions">
        <button onclick={() => showMembersModal = false}>Close</button>
      </div>
    </div>
  </div>
{/if}

{#if showAssignLicenseModal}
  <div class="modal-backdrop">
    <div class="modal">
      <h2>Assign License</h2>
      {#if selectedGroup}
        <p>Assign a license to <strong>{selectedGroup.name}</strong></p>
      {/if}
      <div class="form-group">
        <label>License</label>
        <select bind:value={selectedLicenseId} required>
          <option value="">Select a license...</option>
          {#each availableLicenses.filter(l => l.active) as license}
            <option value={license.id}>{license.name} ({license.license_type})</option>
          {/each}
        </select>
      </div>
      <div class="form-actions">
        <button onclick={() => showAssignLicenseModal = false} disabled={saving}>Cancel</button>
        <button onclick={assignLicense} disabled={saving}>{saving ? 'Assigning...' : 'Assign'}</button>
      </div>
    </div>
  </div>
{/if}

{#if showDeleteModal}
  <div class="modal-backdrop">
    <div class="modal modal-small">
      <h2>Confirm Delete</h2>
      <p>Are you sure you want to delete this group? This action cannot be undone.</p>
      <div class="form-actions">
        <button onclick={() => showDeleteModal = false} disabled={saving}>Cancel</button>
        <button onclick={deleteGroup} disabled={saving} class="danger">{saving ? 'Deleting...' : 'Delete'}</button>
      </div>
    </div>
  </div>
{/if}

<style>
  .groups-page {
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

  .group-list {
    display: grid;
    grid-template-columns: repeat(auto-fill, minmax(300px, 1fr));
    gap: 1rem;
  }

  .group-card {
    padding: 1.5rem;
    border-radius: 0.5rem;
    background: var(--card);
    border: 1px solid var(--muted);
  }

  .group-card h3 {
    margin: 0 0 0.25rem 0;
  }

  .external-id {
    color: var(--muted-foreground);
    font-family: monospace;
    margin: 0 0 1rem 0;
  }

  .group-actions {
    display: flex;
    gap: 0.5rem;
    flex-wrap: wrap;
  }

  .modal-backdrop {
    position: fixed;
    inset: 0;
    background: rgba(0, 0, 0, 0.5);
    display: flex;
    justify-content: center;
    align-items: center;
    z-index: 1000;
  }

  .modal {
    background: var(--card);
    padding: 1.5rem;
    border-radius: 0.5rem;
    max-width: 500px;
    width: 90%;
  }

  .modal-small {
    max-width: 400px;
  }

  .modal h2 {
    margin: 0 0 1rem 0;
  }

  .modal h3 {
    margin: 0 0 1rem 0;
    font-weight: 500;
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

  .form-actions {
    display: flex;
    gap: 0.5rem;
    justify-content: flex-end;
    margin-top: 1.5rem;
  }

  .members-list {
    list-style: none;
    padding: 0;
    margin: 0;
    max-height: 300px;
    overflow-y: auto;
  }

  .members-list li {
    padding: 0.75rem;
    border-bottom: 1px solid var(--muted);
  }

  .members-list li:last-child {
    border-bottom: none;
  }

  .danger {
    background: var(--danger);
    color: var(--danger-foreground);
  }
</style>
