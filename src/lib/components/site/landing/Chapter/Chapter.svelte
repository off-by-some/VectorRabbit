<script lang="ts">
  import type { Snippet } from 'svelte';
  import Band, { type Height, type Tone } from '$lib/components/primitives/layout/Band/Band.svelte';
  import ChapterWords from '$lib/components/site/landing/ChapterWords';

  /** Words beside a picture, or above it where there is one column. */
  type Props = {
    id?: string;
    tone: Tone;
    height?: Height;
    title: string;
    text: string;
    /** Centered in its column, in a box as tall as the rabbit. */
    picture: Snippet;
    pictureSide?: 'left' | 'right';
    /** Under the words. */
    children?: Snippet;
  };

  let { id, tone, height, title, text, picture, pictureSide = 'right', children }: Props = $props();
</script>

<Band {id} {tone} {height}>
  <div class="chapter chapter--{pictureSide} chapter--{height}">
    <div class="chapter__words"><ChapterWords {title} {text} /></div>
    <div class="chapter__picture">{@render picture()}</div>
    <div class="chapter__tools">{@render children?.()}</div>
  </div>
</Band>

<style lang="scss">
  @use 'environments';

  .chapter {
    display: grid;
    grid-template-areas: 'words' 'picture' 'tools';
    grid-template-columns: var(--token-feature-landing-columns);
    gap: var(--token-feature-landing-row) var(--token-feature-landing-gap);
  }

  .chapter__words {
    grid-area: words;
  }

  .chapter__picture {
    grid-area: picture;
    display: grid;
    grid-template-columns: minmax(0, 1fr);
    place-items: center;
  }

  // One rabbit after another, all the same size and in the same place.
  .chapter--tall .chapter__picture {
    grid-template-rows: var(--token-feature-rabbit-whole);
  }

  .chapter__tools {
    grid-area: tools;
    justify-self: var(--token-feature-landing-align);
    display: grid;
    grid-template-columns: minmax(0, 1fr);
    justify-items: var(--token-feature-landing-align);
    gap: var(--token-reference-spacing-3);
    inline-size: min(100%, var(--token-feature-landing-words));

    > :global(*) {
      min-inline-size: 0;
    }
  }

  @include environments.when(spread) {
    .chapter {
      grid-template-areas: 'picture words' 'picture tools';
      grid-template-rows: auto 1fr;
    }

    .chapter--right {
      grid-template-areas: 'words picture' 'tools picture';
      grid-template-columns: var(--token-feature-landing-words) minmax(0, 1fr);
    }

    // Every headline starts at the same height, and what is under it grows downward.
    .chapter--tall {
      .chapter__words {
        padding-block-start: 3.75rem;
      }

      .chapter__picture {
        align-content: start;
        padding-block-start: 3rem;
      }
    }

    // On two lines, however short.
    .chapter__words :global(h2) {
      max-inline-size: 7.2em;
    }

    // Short ones have little under the words, so the two sit against the middle of the picture.
    .chapter--short {
      grid-template-rows: auto auto;
      align-content: center;

      .chapter__words {
        align-self: end;
      }
    }

    .chapter__tools {
      align-content: start;
    }
  }

  @include environments.when(low) {
    .chapter--tall .chapter__words,
    .chapter--tall .chapter__picture {
      padding-block-start: 0;
    }
  }
</style>
