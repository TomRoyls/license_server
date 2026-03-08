<script lang="ts">
  import { onMount } from 'svelte';
  import { canAccessApps } from '../stores.svelte';
  import { appsApi, ApiError } from '../api';
  import type { App } from '../types';

  let apps = $state<App[]>([]);
  let loading = $state(true);
  let error = $state<string | null>(null);

  let showCreateModal = $state(false);
  let showEditModal = $state(false);
  let showDeleteModal = $state(false);
  let selectedApp = $state<App | null>(null);
  let deleteTargetId = $state<number | null>(null);

  let formData = $state({ slug: '', name: '', description: '' });
  let saving = $state(false);

  onMount(async () => {
    if (!canAccessApps()) {
      alert('Access denied');
      return;
    }
    await loadApps();
  });

  async function loadApps() {
    loading = true;
    error = null;
    try {
      apps = await appsApi.list();
    } catch (e) {
      if (e instanceof ApiError) {
        error = e.message;
      } else {
        error = 'Failed to load apps';
      }
    } finally {
      loading = false;
    }
  }

  function openCreateModal() {
    formData = { slug: '', name: '', description: '' };
    showCreateModal = true;
  }

  function openEditModal(app: App) {
    selectedApp = app;
    formData = { slug: app.slug, name: app.name, description: app.description || '' };
    showEditModal = true;
  }

  function openDeleteModal(id: number) {
    deleteTargetId = id;
    showDeleteModal = true;
  }

  async function createApp() {
    saving = true;
    try {
      await appsApi.create(formData);
      showCreateModal = false;
      await loadApps();
    } catch (e) {
      alert('Failed to create app: ' + (e instanceof Error ? e.message : 'Unknown error'));
    } finally {
      saving = false;
    }
  }

  async function updateApp() {
    if (!selectedApp) return;
    saving = true;
    try {
      await appsApi.update(selectedApp.id, formData);
      showEditModal = false;
      selectedApp = null;
      await loadApps();
    } catch (e) {
      alert('Failed to update app: ' + (e instanceof Error ? e.message : 'Unknown error'));
    } finally {
      saving = false;
    }
  }

  async function deleteApp() {
    if (!deleteTargetId) return;
    saving = true;
    try {
      await appsApi.delete(deleteTargetId);
      showDeleteModal = false;
      deleteTargetId = null;
      await loadApps();
    } catch (e) {
      alert('Failed to delete app: ' + (e instanceof Error ? e.message : 'Unknown error'));
    } finally {
      saving = false;
    }
  }
</script>

<div class="apps-page">
  <div class="header">
    <h1>Apps</h1>
    <button onclick={openCreateModal}>Create App</button>
  </div>

  {#if error}
    <div class="error">{error}</div>
  {/if}

  {#if loading}
    <p>Loading...</p>
  {:else}
    <div class="app-list">
      {#each apps as app}
        <div class="app-card">
          <div class="app-info">
            <h3>{app.name}</h3>
            <p class="slug">{app.slug}</p>
            {#if app.description}
              <p class="description">{app.description}</p>
            {/if}
          </div>
          <div class="app-actions">
            <button onclick={() => openEditModal(app)}>Edit</button>
            <button onclick={() => openDeleteModal(app.id)}>Delete</button>
          </div>
        </div>
      {/each}
    </div>
  {/if}
</div>

{#if showCreateModal}
  <div class="modal-backdrop">
    <div class="modal">
      <h2>Create App</h2>
      <form onsubmit={(e) => { e.preventDefault(); createApp(); }}>
        <div class="form-group">
          <label>Slug</label>
          <input type="text" bind:value={formData.slug} required />
        </div>
        <div class="form-group">
          <label>Name</label>
          <input type="text" bind:value={formData.name} required />
        </div>
        <div class="form-group">
          <label>Description</label>
          <textarea bind:value={formData.description}></textarea>
        </div>
        <div class="form-actions">
          <button type="button" onclick={() => showCreateModal = false} disabled={saving}>Cancel</button>
          <button type="submit" disabled={saving}>{saving ? 'Creating...' : 'Create'}</button>
        </div>
      </form>
    </div>
  </div>
{/if}

{#if showEditModal}
  <div class="modal-backdrop">
    <div class="modal">
      <h2>Edit App</h2>
      <form onsubmit={(e) => { e.preventDefault(); updateApp(); }}>
        <div class="form-group">
          <label>Slug</label>
          <input type="text" bind:value={formData.slug} required />
        </div>
        <div class="form-group">
          <label>Name</label>
          <input type="text" bind:value={formData.name} required />
        </div>
        <div class="form-group">
          <label>Description</label>
          <textarea bind:value={formData.description}></textarea>
        </div>
        <div class="form-actions">
          <button type="button" onclick={() => showEditModal = false} disabled={saving}>Cancel</button>
          <button type="submit" disabled={saving}>{saving ? 'Updating...' : 'Update'}</button>
        </div>
      </form>
    </div>
  </div>
{/if}

{#if showDeleteModal}
  <div class="modal-backdrop">
    <div class="modal modal-small">
      <h2>Confirm Delete</h2>
      <p>Are you sure you want to delete this app? This action cannot be undone.</p>
      <div class="form-actions">
        <button onclick={() => showDeleteModal = false} disabled={saving}>Cancel</button>
        <button onclick={deleteApp} disabled={saving} class="danger">{saving ? 'Deleting...' : 'Delete'}</button>
      </div>
    </div>
  </div>
{/if}

<style>
  .apps-page {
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

  .app-list {
    display: grid;
    grid-template-columns: repeat(auto-fill, minmax(300px, 1fr));
    gap: 1rem;
  }

  .app-card {
    padding: 1.5rem;
    border-radius: 0.5rem;
    background: var(--card);
    border: 1px solid var(--muted);
  }

  .app-card h3 {
    margin: 0 0 0.25rem 0;
  }

  .slug {
    color: var(--muted-foreground);
    font-family: monospace;
    margin: 0 0 0.5rem 0;
  }

  .description {
    margin: 0 0 1rem 0;
    color: var(--muted-foreground);
  }

  .app-actions {
    display: flex;
    gap: 0.5rem;
    margin-top: 1rem;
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

  .form-group {
    margin-bottom: 1rem;
  }

  .form-group label {
    display: block;
    margin-bottom: 0.25rem;
    font-weight: 500;
  }

  .form-group input,
  .form-group textarea {
    width: 100%;
    padding: 0.5rem;
    border: 1px solid var(--muted);
    border-radius: 0.25rem;
    font-family: inherit;
  }

  .form-group textarea {
    min-height: 100px;
    resize: vertical;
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
