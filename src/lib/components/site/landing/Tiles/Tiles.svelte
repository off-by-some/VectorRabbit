<script lang="ts" generics="Item extends { label: string }">
  import type { Snippet } from 'svelte';

  /** One choice from a few, each shown as a picture. */
  type Props = {
    /** What there is to choose. */
    label: string;
    items: readonly Item[];
    chosen: Item;
    onpick: (item: Item) => void;
    /** Large ones show their own label, and go on two lines on a phone. */
    size?: 'small' | 'large';
    /** Draws one. */
    children: Snippet<[Item]>;
  };

  let { label, items, chosen, onpick, size = 'small', children }: Props = $props();
</script>

<div class="tiles tiles--{size}" role="group" aria-label={label}>
  {#each items as item (item)}
    <button
      type="button"
      aria-label={item.label}
      aria-pressed={item === chosen}
      onclick={() => onpick(item)}
    >
      <span>{@render children(item)}</span>
      {#if size === 'large'}{item.label}{/if}
    </button>
  {/each}
</div>

<style lang="scss">
  @use 'lib/components/primitives/root' as root;
  @use 'environments';

  .tiles {
    display: grid;
    grid-auto-flow: column;
    grid-auto-columns: minmax(0, 1fr);
    gap: var(--token-reference-spacing-2);
    inline-size: 100%;
  }

  .tiles--large {
    grid-auto-flow: row;
    grid-template-columns: repeat(3, minmax(0, 1fr));
    gap: var(--token-reference-spacing-4);

    @include environments.when(spread) {
      grid-template-columns: repeat(auto-fit, minmax(8rem, 1fr));
      gap: clamp(var(--token-reference-spacing-3), 1.6vw, var(--token-reference-spacing-6));
    }
  }

  button {
    @include root.lift;

    display: grid;
    grid-template-columns: minmax(0, 1fr);
    align-content: start;
    gap: var(--token-reference-spacing-3);
    font-size: var(--token-theme-type-detail);
    font-weight: var(--token-reference-typography-weight-medium);

    &[aria-pressed='true'] {
      font-weight: var(--token-reference-typography-weight-bold);
    }
  }

  span {
    display: grid;
    aspect-ratio: 1;
    padding: 6%;
    border-radius: var(--token-reference-radius-xl);
    background: color-mix(in srgb, currentcolor 6%, transparent);

    [aria-pressed='true'] > & {
      background: var(--token-theme-color-art-paper);
      box-shadow: 0 0 0 0.1875rem currentcolor;
    }
  }

  .tiles--small span {
    background: color-mix(in srgb, var(--token-theme-color-art-paper) 28%, transparent);
  }
</style>
