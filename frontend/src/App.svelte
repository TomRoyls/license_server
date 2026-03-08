<script lang="ts">
  import { onMount } from 'svelte';
  import { getCurrentRoute, navigate } from './router';
  import { authState, fetchUser, logout, isAdmin, canAccessApps, canAccessLicenses, canAccessGroups } from './stores.svelte';
  import Login from './pages/Login.svelte';
  import Dashboard from './pages/Dashboard.svelte';
  import Apps from './pages/Apps.svelte';
  import Licenses from './pages/Licenses.svelte';
  import Groups from './pages/Groups.svelte';

  let currentRoute = $state(getCurrentRoute().route);
  let params = $state(getCurrentRoute().params);

  let authReady = $state(false);

  onMount(async () => {
    await fetchUser();
    authReady = true;
    window.addEventListener('hashchange', handleHashChange);
  });

  function handleHashChange() {
    currentRoute = getCurrentRoute().route;
    params = getCurrentRoute().params;
  }
</script>

<main>
  {#if currentRoute === '/login'}
    <Login />
  {:else}
    <nav>
      <div class="nav-brand">License Server</div>
      <div class="nav-links">
        {#if authState.user}
          <button onclick={() => navigate('/')}>Dashboard</button>
          {#if canAccessApps()}
            <button onclick={() => navigate('/apps')}>Apps</button>
          {/if}
          {#if canAccessLicenses()}
            <button onclick={() => navigate('/licenses')}>Licenses</button>
          {/if}
          {#if canAccessGroups()}
            <button onclick={() => navigate('/groups')}>Groups</button>
          {/if}
          <button onclick={logout}>Logout</button>
        {:else}
          <button onclick={() => navigate('/login')}>Login</button>
        {/if}
      </div>
    </nav>

    <div class="content">
      {#if !authReady}
        <p>Loading...</p>
      {:else if currentRoute === '/'}
        <Dashboard />
      {:else if currentRoute === '/apps'}
        <Apps />
      {:else if currentRoute === '/licenses'}
        <Licenses />
      {:else if currentRoute === '/groups'}
        <Groups />
      {:else}
        <div>Not found</div>
      {/if}
    </div>
  {/if}
</main>

<style>
  main {
    min-height: 100vh;
    display: flex;
    flex-direction: column;
  }

  nav {
    display: flex;
    justify-content: space-between;
    align-items: center;
    padding: 1rem 2rem;
    border-bottom: 1px solid var(--muted);
    background: var(--card);
  }

  .nav-brand {
    font-weight: bold;
    font-size: 1.25rem;
  }

  .nav-links {
    display: flex;
    gap: 0.5rem;
  }

  .content {
    flex: 1;
    padding: 2rem;
  }
</style>
