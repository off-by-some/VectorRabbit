<script lang="ts">
  import type { Snippet } from 'svelte';
  import Wordmark from '$lib/components/site/page/Wordmark';

  type Props = { children?: Snippet };

  let { children }: Props = $props();
</script>

<header>
  <Wordmark />
  <nav aria-label="Main">{@render children?.()}</nav>
</header>

<style lang="scss">
  @use 'lib/components/primitives/root' as root;

  header {
    @include root.band;

    display: flex;
    align-items: center;
    justify-content: space-between;
    gap: var(--token-reference-spacing-3);
    min-block-size: var(--token-feature-header);
    background: var(--token-theme-color-surface-brand);
    color: var(--token-theme-color-text-on-brand);
  }

  // The first link always shows. Others drop off the end where there is no room for them.
  nav {
    display: flex;
    flex-wrap: wrap;
    justify-content: flex-end;
    block-size: var(--token-component-control-size);
    overflow: hidden;
    gap: var(--token-theme-layout-nav);
  }
</style>
