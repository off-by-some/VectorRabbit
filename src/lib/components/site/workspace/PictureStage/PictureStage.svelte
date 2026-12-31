<script lang="ts">
  import { untrack } from 'svelte';
  import Loupe from '$lib/components/site/workspace/Loupe';
  import type { Picture } from '$lib/picture/picture';
  import { paintVector } from '$lib/picture/vector';
  import { toHex, type Triple } from '$lib/editing/palette.js';
  import { clamp } from '$lib/utils/format';
  import { token } from '$lib/utils/tokens';
  import type { Point } from '$lib/workspace/camera.svelte';
  import type { Pick } from '$lib/workspace/editor.svelte';
  import type { Stage } from '$lib/workspace/stage.svelte';

  type Pen = CanvasRenderingContext2D;

  /** The picture itself: drawing it, moving around it, and pointing at it. */
  type Props = { picture: Picture; stage: Stage };

  let { picture, stage }: Props = $props();

  const { camera } = $derived(stage);
  const { vector, comparing, selecting, sampling, overlay } = $derived(stage.behavior);

  const CLICK = 6; // Moving less than this is still a click.
  const TWICE = 320; // Two clicks closer in time than this are a double click.

  let element: HTMLElement;
  let frame: HTMLElement;
  let canvas: HTMLCanvasElement;
  let density = $state(1);
  let sharp = $state.raw<HTMLCanvasElement | null>(null);
  let marquee = $state.raw<[Point, Point] | null>(null);
  let aim = $state.raw<{ at: Point; pixel: Point; hex: string; touch: boolean } | null>(null);
  let moving = $state(false);
  let checker: CanvasPattern | null = null;

  /* ---------------------------------------------------------- drawing */

  const screenBox = (): [number, number, number, number] => [
    camera.x * density,
    camera.y * density,
    camera.picture.width * camera.scale * density,
    camera.picture.height * camera.scale * density,
  ];

  function checkerboard(pen: Pen) {
    const tile = document.createElement('canvas');
    tile.width = tile.height = 20;
    const ink = tile.getContext('2d')!;
    ink.fillStyle = token('--token-theme-color-transparency-light');
    ink.fillRect(0, 0, 20, 20);
    ink.fillStyle = token('--token-theme-color-transparency-dark');
    ink.fillRect(0, 0, 10, 10);
    ink.fillRect(10, 10, 10, 10);
    return pen.createPattern(tile, 'repeat')!;
  }

  function draw() {
    const pen = canvas.getContext('2d')!;
    const box = screenBox();
    const { width, height } = camera.stage;
    const columns = Math.round(width * density);
    const rows = Math.round(height * density);
    if (canvas.width !== columns || canvas.height !== rows) {
      canvas.width = columns;
      canvas.height = rows;
    }
    pen.setTransform(1, 0, 0, 1, 0, 0);
    pen.clearRect(0, 0, columns, rows);

    const side = (from: number, to: number, opaque: boolean, paint: () => void) => {
      if (to <= from) return;
      pen.save();
      pen.beginPath();
      pen.rect(from * density, 0, (to - from) * density, canvas.height);
      pen.clip();
      if (!opaque) {
        pen.fillStyle = checker ??= checkerboard(pen);
        pen.fillRect(...box);
      }
      paint();
      pen.restore();
    };

    pen.imageSmoothingQuality = 'high';
    const split = comparing ? stage.split : 0;
    const at = vector
      ? clamp(camera.x + split * picture.width * camera.scale, camera.left, camera.right)
      : camera.right;
    side(camera.left, at, picture.opaque, () => {
      pen.imageSmoothingEnabled = camera.scale < 1.5;
      pen.drawImage(picture.canvas, ...box);
    });
    if (vector) {
      side(at, camera.right, vector.opaque, () => {
        if (sharp) pen.drawImage(sharp, 0, 0);
        else pen.drawImage(vector.bitmap, ...box);
      });
    }

    if (overlay && vector) {
      const unit = box[2] / vector.width;
      pen.setTransform(unit, 0, 0, box[3] / vector.height, box[0], box[1]);
      pen.lineJoin = 'round';
      overlay(pen, density / unit);
    }
    if (marquee) {
      const [a, b] = marquee;
      pen.setTransform(density, 0, 0, density, 0, 0);
      pen.beginPath();
      pen.rect(Math.min(a.x, b.x), Math.min(a.y, b.y), Math.abs(a.x - b.x), Math.abs(a.y - b.y));
      pen.fillStyle = token('--token-theme-color-marks-fill');
      pen.fill();
      pen.strokeStyle = token('--token-theme-color-marks-line');
      pen.stroke();
    }
  }

  $effect(draw);

  // At rest and closer in, redraw the real curves for exactly this view.
  $effect(() => {
    const box = screenBox();
    const { width, height } = camera.stage;
    sharp = null;
    if (!vector || box[2] <= vector.bitmap.width * 1.02) return;
    const timer = setTimeout(() => {
      const next = document.createElement('canvas');
      next.width = Math.round(width * density);
      next.height = Math.round(height * density);
      const pen = next.getContext('2d')!;
      pen.beginPath();
      pen.rect(...box);
      pen.clip();
      paintVector(pen, vector, box);
      sharp = next;
    }, 200);
    return () => {
      clearTimeout(timer);
    };
  });

  // The room kept for the picture is a box laid out by CSS, so the tokens decide it.
  $effect(() => {
    const shown = picture;
    camera.element = element;
    const measure = () => {
      const { clientWidth: width, clientHeight: height } = element;
      if (!width) return;
      const insets = {
        top: frame.offsetTop,
        left: frame.offsetLeft,
        right: width - frame.offsetLeft - frame.offsetWidth,
        bottom: height - frame.offsetTop - frame.offsetHeight,
      };
      density = Math.min(devicePixelRatio || 1, 3);
      camera.resize({ width, height }, shown, insets);
    };
    const watch = new ResizeObserver(() => {
      untrack(measure);
    });
    watch.observe(element);
    watch.observe(frame);
    untrack(measure); // Before the first paint, so the picture is there from the start.
    return () => {
      watch.disconnect();
    };
  });

  /* --------------------------------------------------------- pointers */

  const pointers = new Map<number, Point>();
  let gesture: '' | 'pan' | 'select' | 'pinch' | 'sample' = '';
  let from: Point = { x: 0, y: 0 };
  let travelled = 0;
  let last = { time: 0, x: 0, y: 0 };

  const placeOf = (event: { clientX: number; clientY: number }) => camera.placeOf(event);
  /** From the stage to the traced picture's own units. */
  const inVector = (point: Point): Point => {
    const { x, y } = camera.toPicture(point);
    return {
      x: (x * (vector?.width ?? 1)) / picture.width,
      y: (y * (vector?.height ?? 1)) / picture.height,
    };
  };
  const howOf = (event: PointerEvent): Pick =>
    event.altKey
      ? 'remove'
      : event.shiftKey || event.metaKey || event.ctrlKey || event.pointerType === 'touch'
        ? 'toggle'
        : 'replace';

  function aimAt(at: Point, touch: boolean) {
    const source = selecting && vector ? vector.bitmap : picture.canvas;
    const { x, y } = camera.toPicture(at);
    const pixel = {
      x: Math.floor((x * source.width) / picture.width),
      y: Math.floor((y * source.height) / picture.height),
    };
    const inside =
      pixel.x >= 0 && pixel.y >= 0 && pixel.x < source.width && pixel.y < source.height;
    const found = inside && source.getContext('2d')!.getImageData(pixel.x, pixel.y, 1, 1).data;
    aim =
      found && found[3] > 127
        ? { at, pixel, touch, hex: toHex([found[0], found[1], found[2]] as Triple) }
        : null;
  }

  function onpointerdown(event: PointerEvent) {
    if (event.button > 1) return;
    const point = placeOf(event);
    if (event.pointerType === 'mouse') event.preventDefault();
    camera.halt();
    // Clicking shouldn't draw the keyboard's focus ring.
    element.focus({ preventScroll: true, focusVisible: false } as FocusOptions);
    pointers.set(event.pointerId, point);
    element.setPointerCapture(event.pointerId);
    travelled = 0;
    from = point;

    if (sampling) {
      gesture = 'sample';
      aimAt(point, event.pointerType !== 'mouse');
    } else if (pointers.size > 1) {
      gesture = 'pinch';
      marquee = null;
    } else if (selecting && event.pointerType === 'mouse' && !event.button) gesture = 'select';
    else {
      gesture = 'pan';
      moving = !camera.fits;
    }
  }

  function onpointermove(event: PointerEvent) {
    const point = placeOf(event);
    const before = pointers.get(event.pointerId);
    if (sampling) {
      if (before || event.pointerType === 'mouse') aimAt(point, event.pointerType !== 'mouse');
      return;
    }
    if (!before) {
      if (event.pointerType === 'mouse') {
        stage.behavior.onhover?.(inVector(point));
      }
      return;
    }
    pointers.set(event.pointerId, point);
    travelled += Math.hypot(point.x - before.x, point.y - before.y);

    if (gesture === 'select') {
      if (travelled > CLICK) marquee = [from, point];
    } else if (gesture === 'pinch' && pointers.size === 2) {
      const other = [...pointers].find(([id]) => id !== event.pointerId)![1];
      const gap = (p: Point) => Math.hypot(p.x - other.x, p.y - other.y) || 1;
      camera.pan((point.x - before.x) / 2, (point.y - before.y) / 2);
      camera.zoomTo((camera.scale * gap(point)) / gap(before), {
        x: (point.x + other.x) / 2,
        y: (point.y + other.y) / 2,
      });
    } else if (gesture === 'pan' && !camera.fits) {
      camera.pan(point.x - before.x, point.y - before.y);
    }
  }

  function release(event: PointerEvent) {
    if (!pointers.delete(event.pointerId)) return;
    const point = placeOf(event);
    const ended = event.type === 'pointerup';

    if (gesture === 'sample') {
      gesture = '';
      if (ended && aim) stage.behavior.onsample?.(aim.hex);
      aim = null;
      return;
    }
    if (pointers.size) return; // The other finger of a pinch is still down.
    moving = false;

    if (marquee) {
      const [a, b] = marquee.map(inVector);
      marquee = null;
      const how = event.shiftKey || event.metaKey || event.ctrlKey ? 'toggle' : 'replace';
      if (ended) stage.behavior.onbox?.(a, b, event.altKey ? 'remove' : how);
    } else if (ended && gesture !== 'pinch' && travelled < CLICK + 2) {
      const again =
        event.timeStamp - last.time < TWICE && Math.hypot(point.x - last.x, point.y - last.y) < 28;
      last = { time: again ? 0 : event.timeStamp, ...point };
      if (selecting) stage.behavior.onpick?.(inVector(point), howOf(event), again);
      else if (again) {
        camera.glideTo(camera.fits ? Math.max(1, camera.fitScale * 3) : camera.fitScale, point);
      }
    }
    gesture = '';
  }

  // Trackpad: two fingers move, pinch zooms. Mouse: the wheel zooms. A gesture keeps the
  // kind it started with, so momentum never flips it half way.
  let wheelEnd = 0;
  let mouseWheel = false;
  function onwheel(event: WheelEvent) {
    event.preventDefault();
    camera.halt();
    if (event.timeStamp - wheelEnd > 180) {
      mouseWheel = event.deltaMode !== 0 || (!event.deltaX && Math.abs(event.deltaY) >= 50);
    }
    wheelEnd = event.timeStamp;
    const unit = [1, 32, camera.stage.height][event.deltaMode];
    const dx = event.deltaX * unit;
    const dy = event.deltaY * unit;
    const at = placeOf(event);
    if (event.ctrlKey || event.metaKey) {
      camera.zoomTo(camera.scale * Math.exp(-clamp(dy, -60, 60) * (mouseWheel ? 0.004 : 0.01)), at);
    } else if (mouseWheel && !event.shiftKey) {
      camera.zoomTo(camera.scale * Math.exp(-clamp(dy, -120, 120) * 0.0025), at);
    } else if (event.shiftKey && !dx) camera.pan(-dy, 0);
    else camera.pan(-dx, -dy);
  }
  $effect(() => {
    // In a frame, the wheel goes on scrolling the page around it.
    if (stage.place === 'frame') return;
    element.addEventListener('wheel', onwheel, { passive: false });
    return () => {
      element.removeEventListener('wheel', onwheel);
    };
  });

  function onkeydown(event: KeyboardEvent) {
    if (!stage.hears(event)) return;
    if (event.metaKey || event.ctrlKey || event.altKey) return;
    if ((event.target as Element).closest('input')) return;
    const move = {
      ArrowLeft: [60, 0],
      ArrowRight: [-60, 0],
      ArrowUp: [0, 60],
      ArrowDown: [0, -60],
    }[event.key];
    if (move && event.target === element && !camera.fits) camera.pan(move[0], move[1]);
    else if (event.key === '+' || event.key === '=') camera.zoomBy(1.5);
    else if (event.key === '-') camera.zoomBy(1 / 1.5);
    else if (event.key === '0') camera.fit();
    else return;
    event.preventDefault();
  }
</script>

<svelte:window {onkeydown} />

<!-- svelte-ignore a11y_no_noninteractive_tabindex -->
<section
  bind:this={element}
  class={[
    'picture-stage',
    !camera.fits && 'picture-stage--zoomed',
    selecting && 'picture-stage--selecting',
    moving && 'picture-stage--moving',
    sampling && 'picture-stage--sampling',
    stage.place === 'frame' && 'picture-stage--framed',
  ]}
  aria-label="Picture"
  tabindex="0"
  {onpointerdown}
  {onpointermove}
  onpointerup={release}
  onpointercancel={release}
  onpointerleave={() => {
    if (pointers.size) return;
    aim = null;
    stage.behavior.onhover?.(null);
  }}
  oncontextmenu={(event) => selecting && event.preventDefault()}
>
  <canvas bind:this={canvas}></canvas>
  <div class="picture-stage__frame" bind:this={frame}></div>
  {#if aim}
    <Loupe
      {...aim}
      stage={camera.stage}
      source={selecting && vector ? vector.bitmap : picture.canvas}
    />
  {/if}
</section>

<style lang="scss">
  .picture-stage {
    grid-area: stage;
    position: relative;
    overflow: hidden;
    background: var(--token-theme-color-surface-stage);
    touch-action: none;
    user-select: none;
    -webkit-user-select: none;
    -webkit-touch-callout: none;

    &:focus-visible {
      outline-offset: -3px;
    }
  }

  .picture-stage--zoomed {
    cursor: grab;
  }

  .picture-stage--selecting {
    cursor: default;
  }

  .picture-stage--moving {
    cursor: grabbing;
  }

  .picture-stage--sampling {
    cursor: crosshair;
  }

  // A finger that moves up or down goes on scrolling the page.
  .picture-stage--framed {
    touch-action: pan-y;
  }

  .picture-stage__frame {
    position: absolute;
    inset: var(--token-feature-stage-band) var(--token-feature-stage-side);
  }

  canvas {
    position: absolute;
    inset: 0;
    inline-size: 100%;
    block-size: 100%;
  }
</style>
