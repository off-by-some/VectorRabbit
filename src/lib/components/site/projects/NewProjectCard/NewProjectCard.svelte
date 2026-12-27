<script lang="ts">
  import Icon from '$lib/components/primitives/media/Icon';
  import Book from '$lib/components/site/projects/Book';

  type Props = { onclick: () => void };

  let { onclick }: Props = $props();
</script>

<article>
  <Book name="New picture" {onclick}>
    <span><Icon name="plus" size={28} weight={2.6} /></span>
  </Book>
</article>

<style lang="scss">
  span {
    place-self: start center;
    display: grid;
    place-items: center;
    inline-size: var(--token-component-control-size-xl);
    aspect-ratio: 1;
    border-radius: var(--token-reference-radius-full);
    background: var(--token-theme-color-action-background);
    color: var(--token-theme-color-action-icon);
  }
</style>
