<script lang="ts">
  import Slider from '$lib/components/primitives/forms/Slider';
  import Icon from '$lib/components/primitives/media/Icon';
  import Card from '$lib/components/primitives/surfaces/Card';
  import Tag from '$lib/components/primitives/surfaces/Tag';
  import Header from '$lib/components/primitives/typography/Header';
  import RabbitFace from '$lib/components/site/landing/RabbitFace';
  import type { StoryRabbit } from '$lib/landing/story.svelte';
  import { clamp } from '$lib/utils/format';

  /** The rabbit as a PNG beside the rabbit as an SVG, at any size. Drag to look around. */
  type Props = { id?: string; rabbit: StoryRabbit; title: string; text: string; sizes: string[] };

  let { id, rabbit, title, text, sizes }: Props = $props();

  // The whole face, and the part of it left in view at the largest size.
  const WHOLE = 1080;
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
  const viewBox = $derived(
    [355 + x - span / 2, 572 + y + 22 * unit - span / 2, span, span]
      .map((value) => value.toFixed(1))
      .join(' '),
  );

  function look(toX: number, toY: number) {
    const free = 0.3 + 0.7 * (1 - share(zoom));
    x = clamp(toX, -300 * free, 300 * free);
    y = clamp(toY, -410 * free, 410 * free);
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

<section class="size-compare" {id}>
  <div class="size-compare__words">
    <Header role="chapter">{title}</Header>
    <p>{text}</p>
  </div>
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
      <RabbitFace
        look={rabbit.look}
        pieces={rabbit.pieces}
        drawing="pixels"
        label="Your rabbit as a PNG, with blocky edges"
        {viewBox}
      />
    </div>
    <div class="stage__side stage__side--shapes">
      <RabbitFace
        look={rabbit.look}
        pieces={rabbit.pieces}
        label="The same rabbit as an SVG, with smooth edges"
        {viewBox}
      />
    </div>
    <div class="stage__line"></div>
    <div class="stage__tag stage__tag--pixels"><Tag>PNG</Tag></div>
    <div class="stage__tag stage__tag--shapes"><Tag tone="dark">SVG</Tag></div>
    <button
      type="button"
      class="stage__bar"
      aria-label="Move the line between PNG and SVG. Use the arrow keys."
      {onkeydown}
    >
      <Icon name="compare" size={22} weight={2.6} />
    </button>
    <div class="stage__size">
      <Card>
        <div class="stage__slider">
          <span>{sizes[0]}</span>
          <Slider
            label="How big, from a sticker to the side of a van"
            value={zoom}
            step={0.5}
            oninput={resize}
          />
          <span>{sizes[1]}</span>
        </div>
      </Card>
    </div>
  </div>
</section>

<style lang="scss">
  @use 'lib/components/primitives/root' as root;

  .size-compare {
    background: var(--token-theme-color-surface-stage);
  }

  .size-compare__words {
    @include root.band;

    display: grid;
    justify-items: center;
    gap: var(--token-reference-spacing-5);
    padding-block: var(--token-feature-landing-space) 2.5rem;
    text-align: center;
  }

  p {
    max-inline-size: 33em;
    font-size: var(--token-theme-type-intro);
    font-weight: var(--token-reference-typography-weight-medium);
    text-wrap: pretty;
  }

  .stage {
    position: relative;
    block-size: var(--token-feature-compare-height);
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

  .stage__line,
  .stage__bar {
    position: absolute;
    inset-inline-start: var(--split);
    transform: translate(-50%, -50%);
  }

  .stage__line {
    inset-block-start: 50%;
    block-size: 100%;
    inline-size: 0.25rem;
    background: var(--token-theme-color-marks-halo);
    box-shadow: 0 0 0 1px var(--token-theme-color-marks-handle);
  }

  .stage__bar {
    inset-block-start: 46%;
    display: grid;
    place-items: center;
    inline-size: 3.5rem;
    block-size: 3.5rem;
    border: 0.25rem solid var(--token-theme-color-marks-halo);
    border-radius: var(--token-reference-radius-full);
    background: var(--token-theme-color-marks-handle);
    color: var(--token-theme-color-marks-halo);
    cursor: ew-resize;
    touch-action: none;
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
