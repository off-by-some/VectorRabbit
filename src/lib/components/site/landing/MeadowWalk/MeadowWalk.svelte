<script lang="ts">
  import { onMount } from 'svelte';
  import Meadow from '$lib/components/site/landing/Meadow';
  import { outlineOf, SIZE, STANDING, trimOf } from '$lib/landing/gait';
  import { meadowRun, NOSE, RUN } from '$lib/landing/meadow-run';

  /** Drag the rabbit, or send him somewhere: pixels ahead of him, shapes behind. */
  let scene: HTMLElement;
  let shapes: HTMLElement;
  let scenery: HTMLElement;
  let runner: HTMLElement;
  let flip: SVGElement;
  let fur: SVGElement;
  let trim: SVGElement;
  let slider: HTMLInputElement;

  onMount(() => meadowRun({ scene, shapes, scenery, runner, flip, fur, trim, slider }));
</script>

<div
  class="meadow-walk"
  bind:this={scene}
  style:--rest="{RUN.rest}%"
  style:--back="{RUN.rest - 100}%"
  style:--forth="{100 - RUN.rest}%"
  style:--nose="{-NOSE}%"
>
  <Meadow drawing="meadow-pixels" label="A meadow made of big square pixels" />
  <div class="shapes" bind:this={shapes}>
    <div class="scenery" bind:this={scenery}>
      <Meadow label="The same meadow as smooth, sharp shapes" />
    </div>
  </div>
  <div class="runner" bind:this={runner}>
    <svg viewBox="0 0 {SIZE.width} {SIZE.height}" aria-hidden="true">
      <g bind:this={flip}>
        <path class="fur" d={outlineOf(STANDING, 'fur')} bind:this={fur} />
        <path class="trim" d={trimOf(STANDING)} bind:this={trim} />
      </g>
    </svg>
  </div>
  <input
    type="range"
    min={RUN.from}
    max={RUN.to}
    step="0.1"
    value={RUN.rest}
    aria-label="Run the rabbit across the meadow to turn pixels into shapes"
    bind:this={slider}
  />
</div>

<style lang="scss">
  .meadow-walk {
    position: relative;
    block-size: var(--token-feature-meadow-height);
    overflow: hidden;
    cursor: grab;
    touch-action: pan-y;
    user-select: none;

    &:active {
      cursor: grabbing;
    }
  }

  .shapes,
  .scenery,
  input {
    position: absolute;
    inset: 0;
    inline-size: 100%;
    block-size: 100%;
  }

  .shapes {
    overflow: hidden;
    transform: translateX(var(--back));
    will-change: transform;
  }

  .scenery {
    transform: translateX(var(--forth));
    will-change: transform;
  }

  .runner {
    position: absolute;
    inset-inline-start: var(--rest);
    inset-block-end: 12%;
    block-size: 79.2%;
    aspect-ratio: 880 / 680;
    transform: translate(calc(var(--nose) + var(--ran, 0px)), 7.35%);
    will-change: transform;
    pointer-events: none;
  }

  svg {
    block-size: 100%;
    overflow: visible;
  }

  .fur {
    fill: var(--token-theme-color-art-ink);
    stroke: var(--token-theme-color-surface-brand);
    stroke-width: 11;
    stroke-linejoin: round;
    paint-order: stroke;
  }

  .trim {
    fill: var(--token-theme-color-art-paper);
  }

  :global(.expecting) {
    .runner {
      visibility: hidden;
    }

    .shapes {
      transform: translateX(-100%);
    }
  }

  // For the keyboard. Pointers take hold of the rabbit himself.
  input {
    appearance: none;
    opacity: 0;
    pointer-events: none;

    &:focus-visible {
      opacity: 1;
      outline-offset: -0.375rem;

      &::-webkit-slider-thumb {
        opacity: 0;
      }
    }
  }
</style>
