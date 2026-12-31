<script lang="ts">
  import type { Snippet } from 'svelte';
  import Band from '$lib/components/primitives/layout/Band';
  import ChapterWords from '$lib/components/site/landing/ChapterWords';
  import type { TwoLines } from '$lib/components/site/landing/ChapterWords/ChapterWords.svelte';

  /** The first screen: what this is, and the way in. */
  type Props = {
    title: TwoLines;
    text: string;
    /** The way in. */
    children: Snippet;
  };

  let { title, text, children }: Props = $props();
</script>

<Band tone="brand">
  <div class="hero">
    <div class="hero__words"><ChapterWords level={1} {title} {text} /></div>
    <div class="hero__action">{@render children()}</div>
  </div>
</Band>

<style lang="scss">
  @use 'environments';

  // Close under the bar at the top, and close to the meadow below.
  .hero {
    display: grid;
    grid-template-columns: var(--token-feature-landing-columns);
    justify-items: var(--token-feature-landing-align);
    gap: var(--token-feature-landing-gap);
    margin-block: calc(var(--token-reference-spacing-5) - var(--token-feature-landing-space))
      calc(var(--token-reference-spacing-6) - var(--token-feature-landing-space));
  }

  .hero__action {
    inline-size: min(100%, var(--token-feature-landing-words));
  }

  @include environments.when(spread) {
    // The headline starts level with the card, and the last line ends level with it.
    .hero__words {
      display: grid;

      > :global(*) {
        align-content: space-between;
      }
    }
  }

  @include environments.when(low) {
    .hero {
      margin-block: calc(var(--token-reference-spacing-1) - var(--token-feature-landing-space))
        calc(var(--token-reference-spacing-2) - var(--token-feature-landing-space));
    }

    .hero__words > :global(*) {
      gap: var(--token-reference-spacing-3);
    }
  }
</style>
