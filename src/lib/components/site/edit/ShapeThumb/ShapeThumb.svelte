<script lang="ts">
  import type { Shape } from '$lib/editing/edit.js';
  import type { Gradient } from '$lib/editing/gradient';
  import { fillWith } from '$lib/picture/vector';
  import { boxOf, pathOf } from '$lib/workspace/editor.svelte';

  /** A few shapes, drawn small. */
  type Props = { shapes: Shape[]; paintOf: (shape: Shape) => string | Gradient };

  let { shapes, paintOf }: Props = $props();

  const SIZE = 72;
  let canvas: HTMLCanvasElement;

  $effect(() => {
    const pen = canvas.getContext('2d')!;
    const [left, top, right, bottom] = boxOf(shapes);
    const scale = (SIZE - 10) / Math.max(right - left, bottom - top, 1);
    pen.setTransform(1, 0, 0, 1, 0, 0);
    pen.clearRect(0, 0, SIZE, SIZE);
    pen.translate(SIZE / 2 - ((left + right) / 2) * scale, SIZE / 2 - ((top + bottom) / 2) * scale);
    pen.scale(scale, scale);
    for (const shape of shapes) fillWith(pen, pathOf(shape), paintOf(shape));
  });
</script>

<canvas bind:this={canvas} width={SIZE} height={SIZE}></canvas>

<style lang="scss">
  canvas {
    flex: none;
    inline-size: 2.25rem;
    block-size: 2.25rem;
    border-radius: var(--token-reference-radius-sm);
    background: var(--token-theme-color-transparency-thumb);
  }
</style>
