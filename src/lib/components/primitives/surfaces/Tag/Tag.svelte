<script lang="ts">
  import type { Snippet } from 'svelte';

  type Props = { tone?: 'light' | 'dark'; children?: Snippet };

  let { tone = 'light', children }: Props = $props();
</script>

<span class="tag tag--{tone}">{@render children?.()}</span>

<style lang="scss">
  .tag {
    display: block;
    padding: var(--token-reference-spacing-1) var(--token-reference-spacing-3);
    border-radius: var(--token-reference-radius-sm);
    background: var(--token-theme-color-surface-raised);
    font-size: var(--token-theme-type-detail);
    font-weight: var(--token-reference-typography-weight-bold);
  }

  .tag--dark {
    background: var(--token-theme-color-surface-inverse);
    color: var(--token-theme-color-text-inverse);
  }
</style>
