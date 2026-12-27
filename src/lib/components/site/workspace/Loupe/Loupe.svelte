<script lang="ts">
  import { clamp } from '$lib/utils/format';
  import { token } from '$lib/utils/tokens';
  import type { Point } from '$lib/workspace/camera.svelte';

  /** Magnifies the pixels under the eyedropper and names their color. */
  type Props = {
    source: HTMLCanvasElement;
    /** In the source's own pixels. */
    pixel: Point;
    /** In the stage. */
    at: Point;
    stage: { width: number; height: number };
    touch: boolean;
    hex: string;
  };

  let { source, pixel, at, stage, touch, hex }: Props = $props();

  const ACROSS = 11;
  const SIZE = 110;
  const WIDTH = 122;
  const HEIGHT = 156;

  let lens: HTMLCanvasElement | undefined = $state();

  // A finger hides what is under it, so sit above.
  const place = $derived.by(() => {
    let x = touch ? at.x - WIDTH / 2 : at.x + 20;
    let y = touch ? at.y - HEIGHT - 28 : at.y + 20;
    if (!touch && x + WIDTH > stage.width - 8) x = at.x - WIDTH - 20;
    if (!touch && y + HEIGHT > stage.height - 8) y = at.y - HEIGHT - 20;
    if (touch && y < 8) x = at.x > stage.width / 2 ? at.x - WIDTH - 40 : at.x + 40;
    return {
      x: clamp(x, 8, stage.width - WIDTH - 8),
      y: clamp(y, 8, stage.height - HEIGHT - 8),
    };
  });

  $effect(() => {
    const context = lens?.getContext('2d');
    if (!context) return;
    const half = (ACROSS - 1) / 2;
    const cell = SIZE / ACROSS;
    context.clearRect(0, 0, SIZE, SIZE);
    context.imageSmoothingEnabled = false;
    context.drawImage(source, pixel.x - half, pixel.y - half, ACROSS, ACROSS, 0, 0, SIZE, SIZE);
    for (const [width, name] of [
      [4, '--token-theme-color-marks-handle'],
      [2, '--token-theme-color-marks-halo'],
    ] as const) {
      context.lineWidth = width;
      context.strokeStyle = token(name);
      context.strokeRect(half * cell, half * cell, cell, cell);
    }
  });
</script>

<div class="loupe" style:transform="translate({place.x}px, {place.y}px)">
  <canvas bind:this={lens} width={SIZE} height={SIZE}></canvas>
  <span><i style:background={hex}></i>{hex}</span>
</div>

<style lang="scss">
  @use 'lib/components/primitives/root' as root;

  .loupe {
    position: absolute;
    inset: 0 auto auto 0;
    z-index: var(--token-reference-layer-overlay);
    padding: var(--token-reference-spacing-1);
    border-radius: var(--token-reference-radius-xl);
    background: var(--token-theme-color-surface-raised);
    box-shadow: var(--token-theme-shadow-floating);
    pointer-events: none;
  }

  canvas {
    border-radius: var(--token-reference-radius-sm);
  }

  span {
    display: flex;
    align-items: center;
    gap: var(--token-reference-spacing-2);
    padding: var(--token-reference-spacing-1) var(--token-reference-spacing-1) 0;
    font-size: var(--token-theme-type-detail);
    font-weight: var(--token-reference-typography-weight-bold);
  }

  i {
    @include root.chip(1.125rem);
  }
</style>
