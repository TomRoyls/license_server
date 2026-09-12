<script lang="ts">
  import { onMount } from 'svelte';
  import { authState, isAdmin, fetchUser } from '../stores.svelte';
  import { appsApi, licensesApi, groupsApi } from '../api';
  import type { App, License, Group } from '../types';

  let apps = $state<App[]>([]);
  let licenses = $state<License[]>([]);
  let groups = $state<Group[]>([]);

  onMount(async () => {
    if (!authState.user) {
      await fetchUser();
    }
    if (isAdmin()) {
      loadStats();
    }
  });

  async function loadStats() {
    try {
      [apps, licenses, groups] = await Promise.all([
        appsApi.list(),
        licensesApi.list(),
        groupsApi.list(),
      ]);
    } catch (e) {
      console.error('Failed to load stats:', e);
    }
  }
</script>

<div class="dashboard">
  <div class="user-info">
    {#if authState.user}
      <div class="user-card">
        <h2>{authState.user.name ?? authState.user.external_id}</h2>
        <p>{authState.user.email ?? '—'}</p>
        {#if authState.user.is_admin}
          <span class="badge admin">Global Admin</span>
        {/if}
        {#if authState.user.groups.length > 0}
          <div class="groups">
            <strong>Groups:</strong>
            <ul>
              {#each authState.user.groups as group}
                <li>{group}</li>
              {/each}
            </ul>
          </div>
        {/if}
      </div>
    {:else if authState.loading}
      <p>Loading user info...</p>
    {:else}
      <p>Not logged in</p>
    {/if}
  </div>

  {#if isAdmin()}
    <div class="stats">
      <div class="stat-card">
        <h3>Apps</h3>
        <p class="stat-number">{apps.length}</p>
      </div>
      <div class="stat-card">
        <h3>Licenses</h3>
        <p class="stat-number">{licenses.length}</p>
      </div>
      <div class="stat-card">
        <h3>Groups</h3>
        <p class="stat-number">{groups.length}</p>
      </div>
    </div>
  {/if}
</div>

<style>
  .dashboard {
    max-width: 1200px;
    margin: 0 auto;
  }

  .user-info {
    margin-bottom: 2rem;
  }

  .user-card {
    padding: 1.5rem;
    border-radius: 0.5rem;
    background: var(--card);
    border: 1px solid var(--muted);
  }

  .user-card h2 {
    margin: 0 0 0.25rem 0;
  }

  .user-card p {
    margin: 0 0 1rem 0;
    color: var(--muted-foreground);
  }

  .badge {
    display: inline-block;
    padding: 0.25rem 0.5rem;
    border-radius: 0.25rem;
    font-size: 0.875rem;
    font-weight: 500;
  }

  .badge.admin {
    background: var(--primary);
    color: var(--primary-foreground);
  }

  .groups {
    margin-top: 1rem;
  }

  .groups ul {
    margin: 0.5rem 0 0 0;
    padding-left: 1.25rem;
  }

  .groups li {
    margin: 0.25rem 0;
  }

  .stats {
    display: grid;
    grid-template-columns: repeat(auto-fit, minmax(250px, 1fr));
    gap: 1rem;
  }

  .stat-card {
    padding: 1.5rem;
    border-radius: 0.5rem;
    background: var(--card);
    border: 1px solid var(--muted);
  }

  .stat-card h3 {
    margin: 0 0 0.5rem 0;
    font-weight: 500;
  }

  .stat-number {
    font-size: 2.5rem;
    font-weight: bold;
    margin: 0;
    color: var(--primary);
  }
</style>
