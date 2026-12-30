<script lang="ts">
  import { follow } from '$lib/components/primitives/behavior/follow';
  import {
    inCss,
    withoutStop,
    withStopAdded,
    withStopAt,
    type Gradient,
  } from '$lib/editing/gradient';

  /** A gradient laid out from start to end. Its colors slide, and a click adds one. */
  type Props = {
    gradient: Gradient;
    /** Which color is in hand. */
    stop: number;
    onpick: (index: number) => void;
    /** While one is dragged. */
    ontry: (gradient: Gradient) => void;
    /** Once it is let go. */
    onsettle: () => void;
    onset: (gradient: Gradient) => void;
  };

  let { gradient, stop, onpick, ontry, onsettle, onset }: Props = $props();

  let track: HTMLElement;

  // The ends stop short of the edges, so the first and last color fit inside.
  const place = (at: number) => `calc(var(--end) + ${at} * (100% - 2 * var(--end)))`;
  const colors = $derived(gradient.stops.map((s) => `${inCss(s)} ${place(s.at)}`).join(', '));

  const alongTrack = ({ clientX }: MouseEvent) => {
    const { left, width } = track.getBoundingClientRect();
    return (clientX - left) / width;
  };

  function grab(event: PointerEvent, index: number) {
    if (event.button) return;
    event.stopPropagation(); // Sliding a color never swipes what the bar is on.
    onpick(index);
    const { at } = gradient.stops[index];
    const from = alongTrack(event);
    follow(event, {
      onmove: (now) => ontry(withStopAt(gradient, index, at + alongTrack(now) - from)),
      onend: onsettle,
    });
  }

  function add(event: MouseEvent) {
    const made = withStopAdded(gradient, alongTrack(event));
    onset(made.gradient);
    onpick(made.index);
  }

  function onkeydown(event: KeyboardEvent, index: number) {
    const by = { ArrowLeft: -0.01, ArrowDown: -0.01, ArrowRight: 0.01, ArrowUp: 0.01 }[event.key];
    if (by) ontry(withStopAt(gradient, index, gradient.stops[index].at + by));
    else if (event.key === 'Delete' || event.key === 'Backspace') {
      onset(withoutStop(gradient, index));
      onpick(Math.max(0, index - 1));
    } else return;
    event.preventDefault();
    event.stopPropagation();
  }
</script>

<div class="gradient-bar" style:--colors={colors}>
  <!-- Adding a color is a shortcut for the pointer: every color can be reached and moved by keys. -->
  <!-- svelte-ignore a11y_click_events_have_key_events, a11y_no_static_element_interactions -->
  <div class="gradient-bar__colors" onclick={add}></div>
  <div class="gradient-bar__track" bind:this={track}>
    {#each gradient.stops as { at, color }, i (i)}
      <button
        type="button"
        role="slider"
        class={{ held: i === stop }}
        aria-label="Color {i + 1}"
        aria-valuemin={0}
        aria-valuemax={100}
        aria-valuenow={Math.round(at * 100)}
        aria-valuetext="{color}, at {Math.round(at * 100)}%"
        style:--at={at}
        style:--color={color}
        onfocus={() => onpick(i)}
        onpointerdown={(event) => grab(event, i)}
        onkeydown={(event) => onkeydown(event, i)}
        onkeyup={onsettle}
      ></button>
    {/each}
  </div>
</div>

<style lang="scss">
  .gradient-bar {
    --end: 0.75rem;

    position: relative;
    min-inline-size: 7rem;
    block-size: var(--token-component-control-size);
  }

  .gradient-bar__colors {
    position: absolute;
    inset: 0.375rem 0;
    border-radius: var(--token-reference-radius-md);
    background:
      linear-gradient(90deg, var(--colors)),
      repeating-conic-gradient(
          var(--token-theme-color-transparency-dark) 0 25%,
          var(--token-theme-color-transparency-light) 0 50%
        )
        0 0 / 0.875rem 0.875rem;
    box-shadow: inset 0 0 0 1px var(--token-theme-color-border-swatch);
    cursor: copy;
  }

  .gradient-bar__track {
    position: absolute;
    inset: 0 var(--end);
    pointer-events: none;
  }

  button {
    position: absolute;
    inset-block: 0;
    inset-inline-start: calc(var(--at) * 100%);
    inline-size: 1.75rem;
    margin-inline-start: -0.875rem;
    pointer-events: auto;
    touch-action: none;
    cursor: ew-resize;

    &::before {
      content: '';
      position: absolute;
      inset: 0.1875rem 0.25rem;
      border: 0.1875rem solid var(--token-theme-color-marks-halo);
      border-radius: var(--token-reference-radius-sm);
      background: var(--color);
      box-shadow:
        0 0 0 1.5px var(--token-theme-color-marks-handle),
        inset 0 0 0 1px var(--token-theme-color-border-swatch);
    }
  }

  .held {
    z-index: 1;

    &::before {
      border-color: var(--token-theme-color-marks-line);
    }
  }
</style>
