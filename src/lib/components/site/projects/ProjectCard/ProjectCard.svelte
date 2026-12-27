<script lang="ts">
  import Menu from '$lib/components/primitives/surfaces/Menu';
  import Book from '$lib/components/site/projects/Book';
  import { fromHex, toLab } from '$lib/editing/palette.js';
  import type { ProjectCard } from '$lib/projects/types';
  import { links } from '$lib/router.svelte';
  import { timeAgo } from '$lib/utils/format';

  type Props = {
    card: ProjectCard;
    onduplicate: () => void;
    onremove: () => void;
  };

  let { card, onduplicate, onremove }: Props = $props();

  let cover = $state('');
  const dark = $derived(toLab(fromHex(card.color))[0] < 58);

  $effect(() => {
    if (!card.cover) return;
    const url = URL.createObjectURL(card.cover);
    cover = url;
    return () => {
      URL.revokeObjectURL(url);
    };
  });
</script>

<article>
  <Book name={card.name} color={card.color} {dark} href={links.work(card.id, card.step)}>
    {#if cover}<img src={cover} alt="" class={{ whole: !card.opaque }} />{/if}
  </Book>
  <div>
    {timeAgo(card.updated)}
    <Menu
      label="Options for {card.name}"
      items={[
        { label: 'Duplicate', icon: 'copy', run: onduplicate },
        { label: 'Delete', icon: 'bin', run: onremove },
      ]}
    />
  </div>
</article>

<style lang="scss">
  article {
    min-inline-size: 0;
  }

  img {
    inline-size: 100%;
    block-size: 100%;
    object-fit: cover;
    object-position: 50% 100%;
  }

  .whole {
    object-fit: contain;
  }

  div {
    display: flex;
    align-items: center;
    justify-content: space-between;
    margin-block-start: var(--token-reference-spacing-1);
    // The menu's dots, not its press area, line up with the cover.
    margin-inline-end: calc(-1 * var(--token-reference-spacing-3));
    color: var(--token-theme-color-text-secondary);
  }
</style>
