<script module lang="ts">
  /** The part on show: left, top, width and height, in the drawing's units. */
  export type View = readonly [left: number, top: number, width: number, height: number];
</script>

<script lang="ts">
  import type { Drawing } from '$lib/editing/drawing';
  import { paintPixels, paintShapes } from '$lib/landing/paint';
  import { SIZE } from '$lib/landing/pictures';

  /** A rabbit, as large as its box allows. */
  type Props = Drawing & {
    /** Left out, it is decoration. */
    label?: string;
    /** As it was traced, or as its PNG was. */
    drawn?: 'shapes' | 'pixels';
    /** Left out, all of it. */
    view?: View;
  };

  let {
    shapes,
    paintOf,
    label,
    drawn = 'shapes',
    view = [0, 0, SIZE.width, SIZE.height],
  }: Props = $props();

  let canvas: HTMLCanvasElement;
  let width = $state(0);
  let height = $state(0);

  $effect(() => {
    if (!width || !height) return;
    const density = Math.min(devicePixelRatio || 1, 3);
    canvas.width = Math.round(width * density);
    canvas.height = Math.round(height * density);
    const [left, top, across, down] = view;
    const scale = Math.min(canvas.width / across, canvas.height / down);
    const pen = canvas.getContext('2d')!;
    pen.setTransform(
      scale,
      0,
      0,
      scale,
      (canvas.width - across * scale) / 2 - left * scale,
      (canvas.height - down * scale) / 2 - top * scale,
    );
    if (drawn === 'pixels') paintPixels(pen, { shapes, paintOf });
    else paintShapes(pen, { shapes, paintOf });
  });
</script>

<canvas
  bind:this={canvas}
  bind:clientWidth={width}
  bind:clientHeight={height}
  role={label ? 'img' : undefined}
  aria-label={label}
  aria-hidden={label ? undefined : 'true'}
></canvas>

<style lang="scss">
  canvas {
    inline-size: 100%;
    block-size: 100%;
    min-block-size: 0;
  }
</style>
