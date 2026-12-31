<script module lang="ts">
  export interface Mark {
    /** 0 at the start of the bar, 1 at the end. */
    at: number;
    color: string;
    label: string;
    /** Read aloud for where it is. */
    value: string;
  }
</script>

<script lang="ts">
  import { follow } from '$lib/components/primitives/behavior/follow';

  /** A bar of color with marks that slide along it. */
  type Props = {
    /** CSS colors from start to end, each with its place from 0 to 1. */
    colors: [color: string, at: number][];
    marks: Mark[];
    /** Which mark is in hand. */
    held: number;
    onpick?: (index: number) => void;
    /** While a mark is moved. */
    onslide: (index: number, at: number) => void;
    /** Once it is let go. */
    onsettle: () => void;
    /** A click between the marks adds one there. Without this, the mark in hand comes along. */
    onadd?: (at: number) => void;
    onremove?: (index: number) => void;
  };

  let { colors, marks, held, onpick, onslide, onsettle, onadd, onremove }: Props = $props();

  const STEP = 0.01;

  let track: HTMLElement;
  let hint = $state(0);

  // The ends stop short of the edges, so the first and last mark fit inside.
  const place = (at: number) => `calc(var(--end) + ${at} * (100% - 2 * var(--end)))`;
  const paint = $derived(colors.map(([color, at]) => `${color} ${place(at)}`).join(', '));

  const alongTrack = ({ clientX }: MouseEvent) => {
    const { left, width } = track.getBoundingClientRect();
    return Math.min(Math.max((clientX - left) / width, 0), 1);
  };

  function grab(event: PointerEvent, index: number) {
    if (event.button) return;
    event.stopPropagation(); // Sliding a mark never swipes what the bar is on.
    onpick?.(index);
    const { at } = marks[index];
    const { clientX } = event;
    const { width } = track.getBoundingClientRect();
    follow(event, {
      onmove: (now) => onslide(index, at + (now.clientX - clientX) / width),
      onend: onsettle,
    });
  }

  function bring(event: PointerEvent) {
    if (event.button || onadd) return;
    event.stopPropagation();
    onslide(held, alongTrack(event));
    follow(event, { onmove: (now) => onslide(held, alongTrack(now)), onend: onsettle });
  }

  function onkeydown(event: KeyboardEvent, index: number) {
    const by = { ArrowLeft: -STEP, ArrowDown: -STEP, ArrowRight: STEP, ArrowUp: STEP }[event.key];
    if (by) onslide(index, marks[index].at + by);
    else if (onremove && (event.key === 'Delete' || event.key === 'Backspace')) onremove(index);
    else return;
    event.preventDefault();
    event.stopPropagation();
  }
</script>

<div class="color-track" style:--colors={paint}>
  <!-- A shortcut for the pointer: there is a button or a key for everything it does. -->
  <!-- svelte-ignore a11y_click_events_have_key_events, a11y_no_static_element_interactions -->
  <div
    class={['color-track__colors', onadd && 'color-track__colors--adds']}
    onclick={(event) => onadd?.(alongTrack(event))}
    onpointerdown={bring}
    onpointermove={(event) => (hint = alongTrack(event))}
  ></div>
  <div class="color-track__marks" bind:this={track}>
    {#if onadd}<i style:--at={hint}></i>{/if}
    {#each marks as { at, color, label, value }, i (i)}
      <button
        type="button"
        role="slider"
        class={{ held: i === held }}
        aria-label={label}
        aria-valuemin={0}
        aria-valuemax={100}
        aria-valuenow={Math.round(at * 100)}
        aria-valuetext={value}
        style:--at={at}
        style:--color={color}
        onfocus={() => onpick?.(i)}
        onpointerdown={(event) => grab(event, i)}
        onkeydown={(event) => onkeydown(event, i)}
        onkeyup={onsettle}
      ></button>
    {/each}
  </div>
</div>

<style lang="scss">
  .color-track {
    --end: 0.75rem;

    position: relative;
    min-inline-size: 7rem;
    block-size: var(--token-component-control-size);
  }

  .color-track__colors {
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
    touch-action: none;
    cursor: pointer;
  }

  .color-track__colors--adds {
    touch-action: auto;
    cursor: copy;
  }

  .color-track__marks {
    position: absolute;
    inset: 0 var(--end);
    pointer-events: none;
  }

  button,
  i {
    position: absolute;
    inset-block: 0;
    inset-inline-start: calc(var(--at) * 100%);
    inline-size: 1.75rem;
    margin-inline-start: -0.875rem;
  }

  button {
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

  // Where a color would go: the outline of a mark, with a plus.
  i {
    display: none;

    &::before {
      content: '+';
      position: absolute;
      inset: 0.375rem 0.25rem;
      display: grid;
      place-items: center;
      border: 2px dashed var(--token-theme-color-marks-halo);
      border-radius: var(--token-reference-radius-sm);
      background: color-mix(in srgb, var(--token-theme-color-marks-handle) 60%, transparent);
      color: var(--token-theme-color-marks-halo);
      font-style: normal;
      font-weight: var(--token-reference-typography-weight-bold);
      line-height: 1;
    }
  }

  @media (hover: hover) {
    .color-track__colors:hover + .color-track__marks i {
      display: block;
    }
  }
</style>
