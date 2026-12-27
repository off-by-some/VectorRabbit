<script lang="ts">
  /**
   * The scenery along the road, as shapes or as big square pixels. It is as tall as its box
   * whatever the width, and repeats to either side, so nothing is ever cropped from the top
   * or stretched to fit.
   */
  type Props = { drawing?: 'meadow' | 'meadow-pixels'; label?: string };

  let { drawing = 'meadow', label }: Props = $props();

  const WIDTH = 1648;
  const REPEATS = [-1, 0, 1];
</script>

<div class="meadow">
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
</style>
