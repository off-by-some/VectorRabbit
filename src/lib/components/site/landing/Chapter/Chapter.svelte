<script lang="ts">
  import type { Snippet } from 'svelte';
  import Header from '$lib/components/primitives/typography/Header';

  /** A band of the landing page: a picture, what it shows, and something to do with it. */
  type Props = {
    id?: string;
    title: string;
    /** Every other piece is said with weight: ["Called a ", "<g> tag", ", so…"]. */
    text: string[];
    tone: 'highlight' | 'inverse' | 'raised';
    /** Puts the picture first where there are two columns. */
    flip?: boolean;
    /** Under the words. */
    tool?: Snippet;
    /** The picture. */
    children?: Snippet;
  };

  let { id, title, text, tone, flip = false, tool, children }: Props = $props();
</script>

<section class={['chapter', `chapter--${tone}`, flip && 'chapter--flip']} {id}>
  <div class="chapter__words">
    <Header role="chapter">{title}</Header>
    <p>
      {#each text as piece, i (i)}{#if i % 2}<strong>{piece}</strong>{:else}{piece}{/if}{/each}
    </p>
  </div>
  <div class="chapter__tool">{@render tool?.()}</div>
  <div class="chapter__art">{@render children?.()}</div>
</section>

<style lang="scss">
  @use 'lib/components/primitives/root' as root;
  @use 'environments';

  .chapter {
    @include root.band;

    display: grid;
    grid-template-areas: 'words' 'art' 'tool';
    grid-template-columns: var(--token-feature-landing-columns);
    justify-items: var(--token-feature-landing-align);
    gap: var(--token-feature-landing-row) var(--token-feature-landing-gap);
    min-block-size: var(--token-feature-landing-chapter);
    padding-block: var(--token-feature-landing-space);
    background: var(--token-theme-color-surface-raised);
    text-align: var(--token-feature-landing-align);
  }

  .chapter--highlight {
    background: var(--token-theme-color-surface-highlight);
    color: var(--token-theme-color-text-on-highlight);
  }

  .chapter--inverse {
    background: var(--token-theme-color-surface-inverse);
    color: var(--token-theme-color-text-inverse);
  }

  .chapter--highlight,
  .chapter--inverse {
    :global(:focus-visible) {
      outline-color: currentcolor;
    }
  }

  .chapter__words {
    grid-area: words;
    display: grid;
    justify-items: var(--token-feature-landing-align);
    align-content: end;
    gap: var(--token-reference-spacing-5);
  }

  .chapter__tool {
    grid-area: tool;
    inline-size: 100%;
    max-inline-size: var(--token-feature-landing-tool);
  }

  .chapter__art {
    grid-area: art;
    align-self: center;
    justify-self: stretch;
    display: grid;
    grid-template-columns: minmax(0, 1fr);
    place-items: center;
  }

  p {
    max-inline-size: 25em;
    font-size: var(--token-theme-type-intro);
    font-weight: var(--token-reference-typography-weight-medium);
    text-wrap: pretty;
  }

  strong {
    font-weight: var(--token-reference-typography-weight-bold);
    white-space: nowrap;
  }

  // The words and the tool sit together against the middle of the picture.
  @include environments.when(spread) {
    .chapter {
      grid-template-areas: '. art' 'words art' 'tool art' '. art';
      grid-template-rows: 1fr auto auto 1fr;
    }

    .chapter--flip {
      grid-template-areas: 'art .' 'art words' 'art tool' 'art .';
    }
  }
</style>
