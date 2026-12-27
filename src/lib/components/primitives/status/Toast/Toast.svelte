<script lang="ts">
  import type { Snippet } from 'svelte';

  /** Dark, because it talks. Light surfaces are the ones you touch. */
  type Props = { children?: Snippet };

  let { children }: Props = $props();
</script>

<div class="toast" role="status">{@render children?.()}</div>

<style lang="scss">
  @use 'lib/components/primitives/root' as root;

  .toast {
    @include root.enter;

    display: flex;
    align-items: center;
    gap: var(--token-reference-spacing-4);
    inline-size: fit-content;
    max-inline-size: 100%;
    padding: var(--token-reference-spacing-2) var(--token-reference-spacing-4);
    text-align: start;
    border-radius: var(--token-reference-radius-md);
    background: var(--token-theme-color-surface-inverse);
    color: var(--token-theme-color-text-inverse);
    font-size: var(--token-theme-type-detail);
    font-weight: var(--token-reference-typography-weight-medium);

    &:empty {
      display: none;
    }
  }
</style>
