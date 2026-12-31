<script lang="ts">
  /**
   * The scenery along the road, as shapes or as big square pixels. It is as tall as its box
   * whatever the width, and repeats to either side, so nothing is ever cropped from the top
   * or stretched to fit. Clouds drift by behind it: smoothly, or one big pixel at a time.
   */
  type Props = { drawing?: 'meadow' | 'meadow-pixels'; label?: string };

  let { drawing = 'meadow', label }: Props = $props();

  const WIDTH = 1648;
  const REPEATS = [-1, 0, 1];
  // One more, for the clouds to arrive from.
  const SKY = [-2, ...REPEATS];
</script>

<div class={['meadow', drawing === 'meadow-pixels' && 'meadow--pixels']}>
  <svg class="clouds" viewBox="0 0 {WIDTH} 400" aria-hidden="true">
    {#each SKY as at (at)}
      <use
        href="#{drawing.replace('meadow', 'meadow-clouds')}"
        x={at * WIDTH}
        width={WIDTH}
        height="400"
      />
    {/each}
  </svg>
  <svg
    viewBox="0 0 {WIDTH} 400"
    role={label ? 'img' : undefined}
    aria-label={label}
    aria-hidden={label ? undefined : 'true'}
  >
    {#each REPEATS as at (at)}
      <use href="#{drawing}" x={at * WIDTH} width={WIDTH} height="400" />
    {/each}
  </svg>
</div>

<style lang="scss">
  .meadow {
    position: absolute;
    inset: 0;
    // The road is where the plants in assets/art/meadow.svg stand.
    background: linear-gradient(
      to top,
      var(--token-theme-color-art-ink) 12%,
      var(--token-theme-color-surface-brand) 0
    );
  }

  svg {
    position: absolute;
    inset-inline-start: 50%;
    block-size: 100%;
    aspect-ratio: 1648 / 400;
    overflow: visible;
    transform: translateX(-50%);
  }

  // Slow enough to notice only when you look twice.
  .clouds {
    animation: drift 210s linear infinite;
    will-change: transform;

    @media (prefers-reduced-motion: reduce) {
      animation: none;
    }
  }

  // As many steps as the drawing is pixels wide.
  .meadow--pixels .clouds {
    animation-timing-function: steps(103);
  }

  @keyframes drift {
    from {
      transform: translateX(-50%);
    }

    to {
      transform: translateX(50%);
    }
  }
</style>
