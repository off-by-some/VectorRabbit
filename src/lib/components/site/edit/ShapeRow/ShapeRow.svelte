<script lang="ts">
  import type { Snippet } from 'svelte';

  /** One line in the list of groups: something to select, with controls on either side. */
  type Props = {
    depth?: number;
    selected: boolean;
    faded?: boolean;
    count?: string;
    before?: Snippet;
    after?: Snippet;
    children?: Snippet;
    onpick: (event: MouseEvent) => void;
    onhover: (over: boolean) => void;
  };

  let {
    depth = 0,
    selected,
    faded = false,
    count,
    before,
    after,
    children,
    onpick,
    onhover,
  }: Props = $props();
</script>

<li
  class={{ selected, faded }}
  style:--depth={depth}
  onpointerenter={(event) => event.pointerType === 'mouse' && onhover(true)}
  onpointerleave={() => onhover(false)}
>
  {@render before?.()}
  <button type="button" onclick={onpick}>
    {@render children?.()}<small>{count}</small>
  </button>
  {@render after?.()}
</li>

<style lang="scss">
  @use 'lib/components/primitives/root' as root;

  li {
    display: flex;
    align-items: center;
    min-block-size: calc(var(--token-component-control-size) + var(--token-reference-spacing-1));
    padding-inline: calc(var(--depth) * 1.375rem) var(--token-reference-spacing-1);
    border-radius: var(--token-reference-radius-md);
    transition: background-color var(--token-reference-motion-duration-fast);

    @include root.hover {
      box-shadow: inset 0 0 0 1px var(--token-theme-color-border-default);
    }
  }

  .selected {
    background: var(--token-theme-color-surface-selected);
  }

  button {
    display: flex;
    flex: 1;
    align-items: center;
    gap: var(--token-reference-spacing-3);
    min-inline-size: 0;
    min-block-size: var(--token-component-control-size);
    font-size: var(--token-theme-type-detail);
    padding-inline: var(--token-reference-spacing-1) var(--token-reference-spacing-2);
    text-align: start;

    .faded & {
      opacity: 0.5;
    }
  }

  small {
    margin-inline-start: auto;
    color: var(--token-theme-color-text-secondary);
    font-size: var(--token-theme-type-detail);
    white-space: nowrap;
  }
</style>
