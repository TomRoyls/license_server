// Ambient module declarations so tsc --noEmit can resolve .svelte imports in .ts files;
// the .svelte files themselves are type-checked by svelte-check.
declare module '*.svelte' {
  import type { Component } from 'svelte';

  const component: Component;
  export default component;
}
