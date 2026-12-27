<script lang="ts">
  import type { Snippet } from 'svelte';

  /** What to do here, in the band under the picture. */
  type Props = { children?: Snippet };

  let { children }: Props = $props();
</script>

<p>{@render children?.()}</p>

<style lang="scss">
  p {
    max-inline-size: 27em;
    padding: var(--token-reference-spacing-1) var(--token-reference-spacing-2);
    // Only shows when the picture is zoomed in behind it.
    border-radius: var(--token-reference-radius-md);
    background: var(--token-theme-color-surface-stage);
    color: var(--token-theme-color-text-secondary);
    font-size: var(--token-theme-type-detail);
    font-weight: var(--token-reference-typography-weight-medium);
    text-align: center;
    text-wrap: balance;
  }
</style>
