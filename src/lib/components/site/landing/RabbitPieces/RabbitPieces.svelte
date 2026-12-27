<script lang="ts">
  import { onMount } from 'svelte';
  import { calm, onScroll } from '$lib/components/primitives/behavior/on-scroll';
  import { colorsOf, EVERY_PIECE, PIECES, type Piece } from '$lib/landing/rabbit';
  import type { StoryRabbit } from '$lib/landing/story.svelte';
  import { clamp } from '$lib/utils/format';

  /** The rabbit comes apart as it is scrolled into view. Tap a piece to pick it. */
  type Props = { rabbit: StoryRabbit };

  let { rabbit }: Props = $props();

  // The room the pieces need, in the drawing's units.
  const VIEW = { x: -105, y: 100, width: 920, height: 1100 };

  let art: HTMLElement;

  onMount(() => {
    if (calm()) return;
    let now = -1;
    let then = 0;
    const settle = (time: number) => {
      const { top, height } = art.getBoundingClientRect();
      // He starts to come apart once his ears are well in view, and is done as the last
      // piece arrives.
      const to = clamp(
        (innerHeight * 0.7 - top) / Math.max(240, height + 40 - innerHeight * 0.3),
        0,
        1,
      );
      const passed = clamp((time - then) / 1000, 0, 0.05);
      then = time;
      now =
        now < 0 || Math.abs(to - now) < 0.001
          ? to
          : now + (to - now) * (1 - Math.exp(-passed / 0.09));
      art.style.setProperty('--apart', now.toFixed(4));
      cancelAnimationFrame(next);
      if (now !== to) next = requestAnimationFrame(settle);
    };
    let next = 0;
    const stop = onScroll(settle);
    return () => {
      stop();
      cancelAnimationFrame(next);
    };
  });

  // One after another: ears first, the mouth last.
  const part = (piece: Piece) => `clamp(0, (var(--apart) - ${PIECES[piece].leaves}) * 1.7, 1)`;
  const middle = ({ box: [left, top, right, bottom] }: (typeof PIECES)[Piece]) =>
    `${(left + right) / 2}px ${(top + bottom) / 2}px`;
  function moved(piece: Piece, unit = '1px') {
    const [x, y, turn] = PIECES[piece].apart;
    const by = (length: number) => `calc(var(--part) * ${length} * ${unit})`;
    return `--part:${part(piece)};transform:translate(${by(x)},${by(y)}) rotate(calc(var(--part) * ${turn}deg))`;
  }
  const place = (piece: Piece) => {
    const [left, top, right, bottom] = PIECES[piece].box;
    const x = (value: number) => `${((value / VIEW.width) * 100).toFixed(2)}%`;
    const y = (value: number) => `${((value / VIEW.height) * 100).toFixed(2)}%`;
    return `left:${x(left - VIEW.x)};top:${y(top - VIEW.y)};width:${x(right - left)};height:${y(bottom - top)}`;
  };
  const corners = ([left, top, right, bottom]: number[]) => [
    [left, top],
    [right, top],
    [left, bottom],
    [right, bottom],
  ];
  const frame = $derived.by(() => {
    const [left, top, right, bottom] = PIECES[rabbit.selected].box;
    return `M${left} ${top}H${right}V${bottom}H${left}Z`;
  });
</script>

<div class="rabbit-pieces" bind:this={art}>
  <svg viewBox="{VIEW.x} {VIEW.y} {VIEW.width} {VIEW.height}" aria-hidden="true">
    <g class="edge" stroke-width="36">
      {#each EVERY_PIECE as piece (piece)}
        {#if rabbit.pieces.includes(piece)}
          <g style={moved(piece)} style:transform-origin={middle(PIECES[piece])}>
            <use href="#face-{PIECES[piece].parts[0]}" />
          </g>
        {/if}
      {/each}
    </g>
    {#each EVERY_PIECE as piece (piece)}
      <g
        style={moved(piece)}
        style:transform-origin={middle(PIECES[piece])}
        opacity={rabbit.pieces.includes(piece) ? 1 : 0.22}
      >
        <use class="edge edge--opening" href="#face-{PIECES[piece].parts[0]}" />
        <g style={colorsOf(rabbit.look, piece)}>
          {#each PIECES[piece].parts as name (name)}<use href="#face-{name}" />{/each}
        </g>
        {#if piece === rabbit.selected}
          <g class="frame">
            <path class="frame__halo" d={frame} />
            <path d={frame} />
            {#each corners(PIECES[piece].box) as [x, y] (x + y * 1000)}
              <path class="frame__handle" d="M{x - 10} {y - 10}h20v20h-20Z" />
            {/each}
          </g>
        {/if}
      </g>
    {/each}
  </svg>
  {#each EVERY_PIECE as piece (piece)}
    <button
      type="button"
      aria-label={PIECES[piece].name}
      aria-pressed={piece === rabbit.selected}
      style="{place(piece)};{moved(piece, `(100cqi / ${VIEW.width})`)}"
      onclick={() => (rabbit.selected = piece)}
    ></button>
  {/each}
</div>

<style lang="scss">
  .rabbit-pieces {
    // How far apart, from 0 to 1. Without a script he simply is.
    --apart: 1;

    container-type: inline-size;
    position: relative;
    inline-size: min(100%, calc(var(--token-feature-rabbit-apart) * 0.836));
    aspect-ratio: 920 / 1100;
  }

  svg {
    position: absolute;
    inset: 0;
    inline-size: 100%;
    block-size: 100%;
    overflow: visible;
  }

  .edge {
    --fur: var(--token-theme-color-art-paper);
    --trim: var(--token-theme-color-art-paper);
    --blaze: var(--token-theme-color-art-paper);
    --mouth: var(--token-theme-color-art-paper);
    --muzzle: var(--token-theme-color-art-paper);

    stroke: var(--token-theme-color-art-paper);
    stroke-linejoin: round;
  }

  // Between two pieces an edge shows only once they part.
  .edge--opening {
    stroke-width: calc(var(--apart) * 36);
  }

  .frame {
    fill: none;
    stroke: var(--token-theme-color-art-accent-soft);
    stroke-width: 5;
    opacity: clamp(0, (var(--apart) - 0.75) * 5, 1);
  }

  .frame__halo {
    stroke: var(--token-theme-color-art-paper);
    stroke-width: 10;
  }

  .frame__handle {
    fill: var(--token-theme-color-art-paper);
  }

  button {
    position: absolute;
  }
</style>
