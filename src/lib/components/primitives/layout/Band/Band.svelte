<script module lang="ts">
  /** What a band is painted with: its background, its text, and a focus ring that shows on both. */
  export type Tone = 'page' | 'raised' | 'stage' | 'brand' | 'highlight' | 'inverse' | 'soil';
  /** The page's steady pace. Left out, a band is as tall as what is in it. */
  export type Height = 'tall' | 'short';
</script>

<script lang="ts">
  import type { Snippet } from 'svelte';

  /** A stretch of page, edge to edge, with what is in it lined up with every other band. */
  type Props = {
    tone: Tone;
    height?: Height;
    id?: string;
    /** Names it for a screen reader, where a title inside doesn't. */
    label?: string;
    children: Snippet;
    /** Under the rest, and free of the margins. */
    bleed?: Snippet;
  };

  let { tone, height, id, label, children, bleed }: Props = $props();
</script>

<section class={['band', `band--${tone}`, height && `band--${height}`]} {id} aria-label={label}>
  <div class="band__inside">{@render children()}</div>
  {@render bleed?.()}
</section>

<style lang="scss">
  @use 'lib/components/primitives/root' as root;

  .band {
    --ring: var(--token-theme-color-text-primary);

    position: relative;
    display: flex;
    flex-direction: column;
    overflow: hidden;

    :global(:focus-visible) {
      outline-color: var(--ring);
    }
  }

  .band--tall {
    min-block-size: var(--token-feature-landing-tall);
  }

  .band--short {
    min-block-size: var(--token-feature-landing-short);
  }

  .band--raised {
    background: var(--token-theme-color-surface-raised);
  }

  .band--stage {
    background: var(--token-theme-color-surface-stage);
  }

  .band--brand {
    --ring: var(--token-theme-color-text-on-brand);

    background: var(--token-theme-color-surface-brand);
    color: var(--token-theme-color-text-on-brand);
  }

  .band--highlight {
    --ring: var(--token-theme-color-text-on-highlight);

    background: var(--token-theme-color-surface-highlight);
    color: var(--token-theme-color-text-on-highlight);
  }

  .band--inverse {
    --ring: var(--token-theme-color-text-inverse);

    background: var(--token-theme-color-surface-inverse);
    color: var(--token-theme-color-text-inverse);
  }

  .band--soil {
    --ring: var(--token-theme-color-text-on-soil);

    background: var(--token-theme-color-surface-soil);
    color: var(--token-theme-color-text-on-soil);
  }

  // Over whatever runs under it to the edges.
  .band__inside {
    @include root.band;

    position: relative;
    z-index: 1;
    display: grid;
    grid-template-columns: minmax(0, 1fr);
    align-content: start;
    padding-block: var(--token-feature-landing-space);

    &:only-child {
      flex: 1;
      align-content: stretch;
    }
  }
</style>
