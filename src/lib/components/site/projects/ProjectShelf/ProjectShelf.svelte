<script lang="ts">
  import type { Snippet } from 'svelte';
  import Section from '$lib/components/primitives/layout/Section';
  import ProjectCard from '$lib/components/site/projects/ProjectCard';
  import NewProjectCard from '$lib/components/site/projects/NewProjectCard';
  import { library } from '$lib/projects/library.svelte';

  type Props = {
    title: string;
    level?: 1 | 2;
    /** Only the newest few. */
    limit?: number;
    /** Starts the shelf with a blank book for a new picture. */
    onnew?: () => void;
    aside?: Snippet;
    children?: Snippet;
  };

  let { title, level, limit = Infinity, onnew, aside, children }: Props = $props();
</script>

<Section id="recent" {title} {level} {aside}>
  {#if library.cards.length || onnew}
    <div class="project-shelf">
      {#if onnew}<NewProjectCard onclick={onnew} />{/if}
      {#each library.cards.slice(0, limit) as card (card.id)}
        <ProjectCard
          {card}
          onduplicate={() => library.duplicate(card)}
          onremove={() => library.remove(card)}
        />
      {/each}
    </div>
  {/if}
  <p>{@render children?.()}</p>
</Section>

<style lang="scss">
  .project-shelf {
    display: grid;
    grid-template-columns: repeat(var(--token-theme-layout-columns-shelf), minmax(0, 1fr));
    gap: var(--token-reference-spacing-5) var(--token-reference-spacing-6);
  }

  p {
    color: var(--token-theme-color-text-secondary);
    text-align: var(--token-theme-layout-align);
    text-wrap: balance;
  }
</style>
