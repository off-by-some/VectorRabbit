<script lang="ts">
  import type { Snippet } from 'svelte';
  import Band from '$lib/components/primitives/layout/Band';
  import Header from '$lib/components/primitives/typography/Header';

  /** A band of an ordinary page: a title, something beside it, and what it is about. */
  type Props = {
    id?: string;
    title: string;
    level?: 1 | 2;
    aside?: Snippet;
    children?: Snippet;
  };

  let { id, title, level = 2, aside, children }: Props = $props();
</script>

<Band tone="page" {id} label={title}>
  <div class="section">
    <div class="section__top">
      <Header {level} role="title">{title}</Header>
      {@render aside?.()}
    </div>
    {@render children?.()}
  </div>
</Band>

<style lang="scss">
  .section {
    display: grid;
    gap: var(--token-reference-spacing-8);
  }

  .section__top {
    display: flex;
    flex-wrap: wrap;
    align-items: center;
    justify-content: space-between;
    gap: var(--token-reference-spacing-2) var(--token-reference-spacing-4);
  }
</style>
