<script lang="ts">
  import Slider from '$lib/components/primitives/forms/Slider';
  import Band from '$lib/components/primitives/layout/Band';
  import Card from '$lib/components/primitives/surfaces/Card';
  import Tag from '$lib/components/primitives/surfaces/Tag';
  import ChapterWords from '$lib/components/site/landing/ChapterWords';
  import RabbitPicture from '$lib/components/site/landing/RabbitPicture';
  import CompareHandle from '$lib/components/site/workspace/CompareHandle';
  import type { Drawing } from '$lib/editing/drawing';
  import { SIZE } from '$lib/landing/pictures';
  import { clamp } from '$lib/utils/format';

  /** The rabbit as a PNG beside the rabbit as an SVG, at any size. Drag to look around. */
  type Props = Drawing & {
    id?: string;
    title: string;
    text: string;
    /** The two halves. */
    kinds: { pixels: string; shapes: string };
    /** The two ends of the slider. */
    sizes: { smallest: string; largest: string };
  };

  let { id, shapes, paintOf, title, text, kinds, sizes }: Props = $props();

  // All of him with some air, and the part of that left in view at the largest size.
  const WHOLE = SIZE.height * 1.27;
  const CLOSEST = 0.12;

  let width = $state(1440);
  let height = $state(634);
  let zoom = $state(0);
  let split = $state(50);
  /** How far the view was dragged, in the drawing's units. */
  let x = $state(0);
  let y = $state(0);

  const share = (at: number) => CLOSEST ** (at / 100);
  const span = $derived(WHOLE * share(zoom));
  const unit = $derived(span / Math.min(width, height));
  /** Room for the labels above him, and for the slider below, in pixels. */
  const LIFT = 10;
  const view = $derived([
    SIZE.width / 2 + x - span / 2,
    SIZE.height / 2 + y + LIFT * unit - span / 2,
    span,
    span,
  ] as const);

  function look(toX: number, toY: number) {
    const free = 0.3 + 0.7 * (1 - share(zoom));
    x = clamp(toX, -600 * free, 600 * free);
    y = clamp(toY, -820 * free, 820 * free);
  }
  function resize(to: number) {
    // On the way out, the rabbit drifts back to the middle.
    const kept = to < zoom ? (1 - share(to)) / (1 - share(zoom)) : 1;
    zoom = to;
    look(x * kept, y * kept);
  }

  let held: { bar: boolean; x: number; y: number } | null = null;

  function drag(event: PointerEvent & { currentTarget: HTMLElement }) {
    if (!held) return;
    if (held.bar) {
      const box = event.currentTarget.getBoundingClientRect();
      split = clamp(((event.clientX - box.left) / box.width) * 100, 6, 94);
    } else look(x - (event.clientX - held.x) * unit, y - (event.clientY - held.y) * unit);
    held = { bar: held.bar, x: event.clientX, y: event.clientY };
  }
  function onkeydown(event: KeyboardEvent) {
    const by = { ArrowLeft: -4, ArrowRight: 4 }[event.key];
    if (!by) return;
    event.preventDefault();
    split = clamp(split + by, 6, 94);
  }
</script>

<Band {id} tone="stage" height="tall">
  <ChapterWords {title} {text} align="center" />
  {#snippet bleed()}
    <!-- The bar and the slider do the same from the keyboard. -->
    <!-- svelte-ignore a11y_no_static_element_interactions -->
    <div
      class="stage"
      style:--split="{split}%"
      bind:clientWidth={width}
      bind:clientHeight={height}
      onpointerdown={(event) => {
        const target = event.target as Element;
        if (event.button || target.closest('.stage__size')) return;
        held = { bar: !!target.closest('.stage__bar'), x: event.clientX, y: event.clientY };
        event.currentTarget.setPointerCapture(event.pointerId);
      }}
      onpointermove={drag}
      onpointerup={() => (held = null)}
      onpointercancel={() => (held = null)}
    >
      <div class="stage__side stage__side--pixels">
        <RabbitPicture
          {shapes}
          {paintOf}
          {view}
          drawn="pixels"
          label="Your rabbit as a PNG, with blocky edges"
        />
      </div>
      <div class="stage__side stage__side--shapes">
        <RabbitPicture
          {shapes}
          {paintOf}
          {view}
          label="The same rabbit as an SVG, with smooth edges"
        />
      </div>
      <div class="stage__tag stage__tag--pixels"><Tag>{kinds.pixels}</Tag></div>
      <div class="stage__tag stage__tag--shapes"><Tag tone="dark">{kinds.shapes}</Tag></div>
      <button
        type="button"
        class="stage__bar"
        aria-label="Move the line between PNG and SVG. Use the arrow keys."
        {onkeydown}
      >
        <CompareHandle />
      </button>
      <div class="stage__size">
        <Card>
          <div class="stage__slider">
            <span>{sizes.smallest}</span>
            <Slider
              label="How big, from a sticker to the side of a van"
              value={zoom}
              step={0.5}
              oninput={resize}
            />
            <span>{sizes.largest}</span>
          </div>
        </Card>
      </div>
    </div>
  {/snippet}
</Band>

<style lang="scss">
  .stage {
    position: relative;
    // The words above keep their own space below.
    flex: 1 0 var(--token-feature-compare-height);
    margin-block-start: calc(2.5rem - var(--token-feature-landing-space));
    overflow: hidden;
    cursor: grab;
    touch-action: pan-y;
    user-select: none;

    &:active {
      cursor: grabbing;
    }
  }

  .stage__side {
    position: absolute;
    inset: 0;
  }

  .stage__side--pixels {
    background: var(--token-theme-color-surface-stage-deep);
    clip-path: inset(0 calc(100% - var(--split)) 0 0);
  }

  .stage__side--shapes {
    clip-path: inset(0 0 0 var(--split));
  }

  .stage__bar {
    position: absolute;
    inset-block: 0;
    inset-inline-start: calc(var(--split) - 1.5rem);
    display: grid;
    place-items: center;
    inline-size: 3rem;
    cursor: ew-resize;
    touch-action: none;
    outline: none;
  }

  .stage__tag {
    position: absolute;
    inset-block-start: var(--token-reference-spacing-5);
  }

  .stage__tag--pixels {
    inset-inline-end: calc(100% - var(--split) + var(--token-reference-spacing-5));
  }

  .stage__tag--shapes {
    inset-inline-start: calc(var(--split) + var(--token-reference-spacing-5));
  }

  .stage__size {
    position: absolute;
    inset-inline: var(--token-reference-spacing-5);
    inset-block-end: var(--token-reference-spacing-6);
    max-inline-size: 35rem;
    margin-inline: auto;
    cursor: default;
  }

  .stage__slider {
    display: grid;
    grid-template-columns: auto minmax(0, 1fr) auto;
    align-items: center;
    gap: var(--token-reference-spacing-4);
    padding-inline: var(--token-reference-spacing-4);
    font-size: var(--token-theme-type-body);
    font-weight: var(--token-reference-typography-weight-bold);
    white-space: nowrap;
  }
</style>
