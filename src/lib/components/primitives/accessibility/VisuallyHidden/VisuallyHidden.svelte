<script lang="ts">
  import type { Snippet } from 'svelte';

  type Props = { as?: 'span' | 'h1' | 'h2' | 'p'; children?: Snippet; [key: string]: unknown };

  let { as = 'span', children, ...rest }: Props = $props();
</script>

<svelte:element this={as} class="visually-hidden" {...rest}>{@render children?.()}</svelte:element>

<style lang="scss">
  .visually-hidden {
    position: absolute;
    inline-size: 1px;
    block-size: 1px;
    overflow: hidden;
    clip-path: inset(50%);
    white-space: nowrap;
  }
</style>
