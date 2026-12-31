<script lang="ts">
  import type { Snippet } from 'svelte';
  import Art from '$lib/components/primitives/media/Art';
  import { links } from '$lib/router.svelte';

  type Props = {
    size?: 'sm' | 'md';
    /** Stands in for the face. */
    mark?: Snippet;
  };

  let { size = 'md', mark }: Props = $props();
</script>

<a class="wordmark wordmark--{size}" href={links.home} aria-label="VectorRabbit home">
  {#if mark}<span>{@render mark()}</span>{:else}<Art name="face" height="1.8em" />{/if}VectorRabbit
</a>

<style lang="scss">
  .wordmark {
    display: flex;
    align-items: center;
    gap: 0.5em;
    min-block-size: var(--token-component-control-size);
    font-size: var(--token-theme-type-lead);
    font-weight: var(--token-reference-typography-weight-bold);
    letter-spacing: var(--token-reference-typography-letter-spacing-tight);
  }

  // He tilts his head at you.
  .wordmark :global(svg) {
    transform-origin: 50% 80%;
    transition: transform var(--token-reference-motion-duration-normal)
      var(--token-reference-motion-easing-spring);
  }

  @media (hover: hover) {
    .wordmark:hover :global(svg) {
      transform: rotate(-8deg);
    }
  }

  span {
    block-size: 2.2em;
    aspect-ratio: 610 / 810;
  }

  .wordmark--sm {
    font-size: var(--token-theme-type-body);
  }
</style>
