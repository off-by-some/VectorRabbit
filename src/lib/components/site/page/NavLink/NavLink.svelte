<script lang="ts">
  import type { Snippet } from 'svelte';

  type Props = { href?: string; onclick?: () => void; children?: Snippet };

  let { href, onclick, children }: Props = $props();
</script>

{#if href}
  <a class="nav-link" {href}>{@render children?.()}</a>
{:else}
  <button type="button" class="nav-link" {onclick}>{@render children?.()}</button>
{/if}

<style lang="scss">
  .nav-link {
    display: inline-flex;
    align-items: center;
    min-block-size: var(--token-component-control-size);
    font-weight: var(--token-reference-typography-weight-bold);
    white-space: nowrap;

    &:hover {
      text-decoration: underline 2px;
      text-underline-offset: 6px;
    }
  }
</style>
