<script lang="ts">
  import { untrack, type Snippet } from 'svelte';
  import IconButton from '$lib/components/primitives/actions/IconButton';
  import { follow } from '$lib/components/primitives/behavior/follow';
  import RabbitPicture from '$lib/components/site/landing/RabbitPicture';
  import type { Shape } from '$lib/editing/edit.js';
  import { SIZE } from '$lib/landing/pictures';
  import { isTouch } from '$lib/utils/platform';
  import { Camera, type Point } from '$lib/workspace/camera.svelte';
  import type { Box, Editor } from '$lib/workspace/editor.svelte';
  import { CLICK, clickCounter, howOf } from '$lib/workspace/pointing';

  /**
   * A rabbit whose shapes are selected as they are in the editor: click, Shift and click, drag a
   * box, tap, and click twice to go into a group.
   */
  type Props = {
    editor: Editor;
    /** What each shape is called, for the buttons over them. */
    nameOf: (shape: Shape) => string;
    /** Takes back the last change. Left out while there is none. */
    onundo?: () => void;
    /** Laid over the picture. The camera says where that is. */
    children?: Snippet<[Camera]>;
  };

  let { editor, nameOf, onundo, children }: Props = $props();

  const NO_ROOM = { top: 0, right: 0, bottom: 0, left: 0 };
  const camera = new Camera();
  let element: HTMLElement;
  let width = $state(0);
  let height = $state(0);

  $effect.pre(() => {
    const stage = { width, height };
    if (width && height) untrack(() => camera.resize(stage, SIZE, NO_ROOM));
  });
  $effect(() => {
    camera.element = element;
  });

  const { shapes } = $derived(editor.visible);
  /** With the color that is being tried on, before it is settled on. */
  const paintOf = $derived.by(() => {
    const { trial, gradient, picked } = editor;
    return (shape: Shape) =>
      trial && picked.has(shape) ? (gradient ?? trial) : editor.paintOf(shape);
  });
  const outline = (some: Iterable<Shape>) => [...some].map(({ d }) => d).join('');

  const hint = $derived.by(() => {
    if (!editor.picked.size)
      return isTouch ? 'Tap shapes to select them' : 'Click a shape, or drag a box around several';
    if (editor.whole)
      return isTouch
        ? 'Double tap a shape to select it by itself'
        : 'Double-click a shape to select it by itself';
    return isTouch ? 'Tap more shapes to select them too' : 'Hold Shift to select more shapes';
  });

  /* --------------------------------------------------------- pointers */

  /** What a dragged box covers. */
  let box = $state.raw<Box | null>(null);
  const between = (a: Point, b: Point): Box => [
    Math.min(a.x, b.x),
    Math.min(a.y, b.y),
    Math.max(a.x, b.x),
    Math.max(a.y, b.y),
  ];
  const isAgain = clickCounter();

  function onpointerdown(event: PointerEvent) {
    // Handles and buttons on the picture are pressed for themselves.
    if (event.button || (event.target as Element).closest('button')) return;
    const from = camera.placeOf(event);
    let far = false;
    editor.offer([]);
    follow(event, {
      onmove: (now) => {
        const to = camera.placeOf(now);
        far ||= Math.hypot(to.x - from.x, to.y - from.y) > CLICK;
        if (far && event.pointerType === 'mouse') box = between(from, to);
      },
      onend: (dropped, end) => {
        const covered = box;
        box = null;
        if (!dropped) return;
        if (covered) {
          const [left, top, right, bottom] = covered;
          const [a, b] = [
            { x: left, y: top },
            { x: right, y: bottom },
          ].map((corner) => camera.toPicture(corner));
          editor.pickBox(between(a, b), howOf(end));
          return;
        }
        if (far) return;
        const { x, y } = camera.toPicture(from);
        const again = isAgain(end, from);
        // A tap beside everything lets go of it, as Escape does.
        if (end.pointerType === 'touch' && !editor.shapeAt(x, y)) editor.selectNone();
        else editor.pick(x, y, howOf(end, again), again);
      },
    });
  }

  function onpointermove(event: PointerEvent) {
    if (event.pointerType !== 'mouse' || event.buttons) return;
    const { x, y } = camera.toPicture(camera.placeOf(event));
    if ((event.target as Element).closest('button')) editor.offer([]);
    else editor.hover(x, y);
  }

  function onkeydown(event: KeyboardEvent) {
    const key = event.key.toLowerCase();
    const command = event.metaKey || event.ctrlKey;
    const run = command
      ? { a: editor.selectAll, z: event.shiftKey ? undefined : onundo }[key]
      : { escape: editor.selectNone }[key];
    if (!run) return;
    event.preventDefault();
    run();
  }
</script>

<div class="rabbit-stage">
  <!-- Every shape in here is a button of its own. This is for the space between them. -->
  <!-- svelte-ignore a11y_no_static_element_interactions -->
  <div
    class="picture"
    bind:this={element}
    bind:clientWidth={width}
    bind:clientHeight={height}
    {onpointerdown}
    {onpointermove}
    onpointerleave={() => editor.offer([])}
    {onkeydown}
  >
    <RabbitPicture {shapes} {paintOf} />
    {#if width}
      <svg>
        <g transform="translate({camera.x} {camera.y}) scale({camera.scale})">
          <!-- From the bottom up, as they are drawn. -->
          {#each shapes as shape (shape)}
            <path
              class="shape"
              d={shape.d}
              role="button"
              tabindex="0"
              aria-label={nameOf(shape)}
              aria-pressed={editor.picked.has(shape)}
              onkeydown={(event) => {
                if (event.key !== 'Enter' && event.key !== ' ') return;
                event.preventDefault();
                editor.pickShape(shape, howOf(event), false);
              }}
            />
          {/each}
          {#if editor.offered.length}
            <path class="halo" d={outline(editor.offered)} />
            <path class="line" d={outline(editor.offered)} />
          {/if}
          {#if editor.picked.size}
            <path class="halo halo--picked" d={outline(editor.picked)} />
            <path class="line line--picked" d={outline(editor.picked)} />
          {/if}
        </g>
      </svg>
      {#if box}
        <div
          class="marquee"
          style:left="{box[0]}px"
          style:top="{box[1]}px"
          style:width="{box[2] - box[0]}px"
          style:height="{box[3] - box[1]}px"
        ></div>
      {/if}
      <div class="over">
        {@render children?.(camera)}
        {#if onundo}
          <span class="undo" style:right="{camera.stage.width - camera.right}px">
            <IconButton
              icon="undo"
              label="Undo"
              keys="Mod Z"
              variant="raised"
              tip="end"
              onclick={onundo}
            />
          </span>
        {/if}
      </div>
    {/if}
  </div>
  <p>
    {#if width}{hint}{/if}
  </p>
</div>

<style lang="scss">
  .rabbit-stage {
    display: grid;
    grid-template-rows: minmax(0, 1fr) auto;
    gap: var(--token-reference-spacing-3);
    inline-size: 100%;
    block-size: 100%;
  }

  .picture {
    position: relative;
    // The page still scrolls and zooms from here, but a double tap is ours.
    touch-action: manipulation;
    user-select: none;
    -webkit-user-select: none;
    -webkit-touch-callout: none;
    -webkit-tap-highlight-color: transparent;
  }

  p {
    // As tall without words, so nothing moves when they come.
    min-block-size: 1.5em;
    font-size: var(--token-theme-type-detail);
    font-weight: var(--token-reference-typography-weight-medium);
    text-align: center;
    opacity: 0.75;
  }

  .marquee {
    position: absolute;
    border: 1px solid var(--token-theme-color-marks-line);
    background: var(--token-theme-color-marks-fill);
    pointer-events: none;
  }

  .undo {
    position: absolute;
    top: 0;
    color: var(--token-theme-color-text-primary);
  }

  svg,
  .over {
    position: absolute;
    inset: 0;
    inline-size: 100%;
    block-size: 100%;
  }

  svg {
    overflow: visible;
  }

  .shape {
    fill: transparent;
    cursor: pointer;
    // It would follow the box a shape is in, and not the shape.
    outline: none;

    &:focus-visible {
      stroke: var(--ring);
      stroke-width: 6px;
      stroke-dasharray: 8 6;
      vector-effect: non-scaling-stroke;
    }
  }

  .halo,
  .line {
    fill: none;
    pointer-events: none;
    vector-effect: non-scaling-stroke;
  }

  .halo {
    stroke: var(--token-theme-color-marks-halo);
    stroke-width: 3.5px;
  }

  .line {
    stroke: var(--token-theme-color-marks-line);
    stroke-width: 1.5px;
  }

  .halo--picked {
    stroke-width: 5px;
  }

  .line--picked {
    stroke-width: 2.5px;
  }

  // Only what is meant to be held gets in the way of the shapes.
  .over {
    pointer-events: none;

    :global(*) {
      pointer-events: none;
    }

    :global(button) {
      pointer-events: auto;
    }
  }
</style>
