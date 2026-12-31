<script lang="ts">
  import type { Snippet } from 'svelte';
  import Icon, { type IconName } from '$lib/components/primitives/media/Icon';

  type Props = {
    href?: string;
    onclick?: () => void;
    /** Before the words, and instead of them where there is little room. */
    icon?: IconName;
    children?: Snippet;
  };

  let { href, onclick, icon, children }: Props = $props();
</script>

{#snippet inside()}
  {#if icon}<Icon name={icon} size={22} /><span>{@render children?.()}</span>
  {:else}{@render children?.()}{/if}
{/snippet}

{#if href}
  <a class="nav-link" {href}>{@render inside()}</a>
{:else}
  <button type="button" class="nav-link" {onclick}>{@render inside()}</button>
{/if}

<style lang="scss">
  @use 'environments';

  .nav-link {
    position: relative;
    display: inline-flex;
    align-items: center;
    gap: var(--token-reference-spacing-2);
    min-block-size: var(--token-component-control-size);
    font-weight: var(--token-reference-typography-weight-bold);
    white-space: nowrap;

    &:hover {
      text-decoration: underline 2px;
      text-underline-offset: 6px;
    }
  }

  // Still read aloud where it isn't shown.
  span {
    position: absolute;
    inset-inline-end: 0;
    clip-path: inset(50%);

    @include environments.when(wide) {
      position: static;
      clip-path: none;
    }
  }
</style>
