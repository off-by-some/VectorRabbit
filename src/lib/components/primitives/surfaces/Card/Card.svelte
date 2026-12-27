<script lang="ts">
  import type { Snippet } from 'svelte';

  /** Something floating over the picture. */
  type Props = { padding?: 'sm' | 'md'; children?: Snippet; [key: string]: unknown };

  let { padding = 'sm', children, ...rest }: Props = $props();
</script>

<div class="card card--{padding}" {...rest}>{@render children?.()}</div>

<style lang="scss">
  .card {
    border-radius: var(--token-reference-radius-xl);
    background: var(--token-theme-color-surface-raised);
    box-shadow: var(--token-theme-shadow-floating);
    font-size: var(--token-theme-type-detail);
  }

  .card--sm {
    padding: var(--token-reference-spacing-1);
  }

  .card--md {
    padding: var(--token-reference-spacing-3);
  }
</style>
