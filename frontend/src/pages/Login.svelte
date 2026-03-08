<script lang="ts">
  import { authApi, ApiError } from '../api';

  let loading = $state(false);
  let error = $state<string | null>(null);

  async function loginWithSSO() {
    loading = true;
    error = null;
    try {
      const response = await authApi.getLoginUrl();
      window.location.href = response.redirect_url;
    } catch (e) {
      if (e instanceof ApiError) {
        error = e.message;
      } else {
        error = 'Failed to initiate login';
      }
    } finally {
      loading = false;
    }
  }
</script>

<div class="login-container">
  <div class="login-card">
    <h1>License Server</h1>
    <p>Admin Panel</p>

    <button onclick={loginWithSSO} disabled={loading}>
      {loading ? 'Connecting...' : 'Login with SSO'}
    </button>

    {#if error}
      <div class="error">{error}</div>
    {/if}
  </div>
</div>

<style>
  .login-container {
    display: flex;
    justify-content: center;
    align-items: center;
    min-height: 100vh;
    background: var(--faint);
  }

  .login-card {
    padding: 2rem;
    border-radius: 0.5rem;
    box-shadow: 0 1px 3px rgba(0, 0, 0, 0.1);
    background: var(--card);
    max-width: 400px;
    width: 100%;
    text-align: center;
  }

  .login-card h1 {
    margin: 0 0 0.5rem 0;
  }

  .login-card p {
    color: var(--muted-foreground);
    margin: 0 0 2rem 0;
  }

  .login-card button {
    width: 100%;
    padding: 0.75rem;
  }

  .error {
    margin-top: 1rem;
    padding: 0.75rem;
    background: var(--danger);
    color: var(--danger-foreground);
    border-radius: 0.25rem;
  }
</style>
