<script lang="ts">
  import { inside, isFolder, restingAt } from '$lib/landing/folders';
  import { boxAround, colorsOf, PIECES, type Move, type Piece } from '$lib/landing/rabbit';
  import type { StoryRabbit } from '$lib/landing/story.svelte';

  /** The rabbit in pieces and groups. Pieces that are grouped come together. */
  type Props = { rabbit: StoryRabbit };

  let { rabbit }: Props = $props();

  // The room the pieces need, in the drawing's units.
  const VIEW = { x: -105, y: 30, width: 920, height: 1240 };
  const percent = (value: number, of: number) => `${((value / of) * 100).toFixed(2)}%`;
  const place = (left: number, top: number, right: number, bottom: number) =>
    `left:${percent(left - VIEW.x, VIEW.width)};top:${percent(top - VIEW.y, VIEW.height)};` +
    `width:${percent(right - left, VIEW.width)};height:${percent(bottom - top, VIEW.height)}`;

  const spots = $derived.by(() => {
    const alone = rabbit.units.length === 1;
    const homes = new Map<Piece, { move: Move; loose: boolean }>();
    for (const unit of rabbit.units) {
      const pieces = inside(unit);
      const home: Move = [0, restingAt(pieces, alone), 0];
      for (const piece of pieces) {
        const loose = !isFolder(unit) && !alone;
        homes.set(piece, { move: loose ? PIECES[piece].waits : home, loose });
      }
    }
    return rabbit.pieces.map((piece) => ({
      piece,
      ...homes.get(piece)!,
      on: rabbit.chosen.includes(piece),
    }));
  });

  const tags = $derived(
    rabbit.units.filter(isFolder).map((folder) => {
      const pieces = inside(folder);
      const [left, top, right, bottom] = boxAround(pieces);
      const y = restingAt(pieces, rabbit.units.length === 1);
      return {
        name: folder.name,
        style: place(left - 40, top - 44 + y, right + 40, bottom + 22 + y),
      };
    }),
  );

  const moved = ([x, y, turn]: Move, unit = '1px') =>
    `transform:translate(calc(${x} * ${unit}),calc(${y} * ${unit})) rotate(${turn}deg)`;
  const middle = (piece: Piece) => {
    const [left, top, right, bottom] = PIECES[piece].box;
    return `${(left + right) / 2}px ${(top + bottom) / 2}px`;
  };
</script>

{#snippet layer(kind: 'ring' | 'edge')}
  <g class={kind}>
    {#each spots as { piece, move, on } (piece)}
      <g class="slide" style={moved(move)} style:transform-origin={middle(piece)}>
        <use
          class="slide"
          href="#face-{PIECES[piece].parts[0]}"
          stroke-width={kind === 'ring' && on ? 66 : 36}
        />
      </g>
    {/each}
  </g>
{/snippet}

<div class="rabbit-groups">
  <svg viewBox="{VIEW.x} {VIEW.y} {VIEW.width} {VIEW.height}" aria-hidden="true">
    {@render layer('ring')}
    {@render layer('edge')}
    {#each spots as { piece, move, loose } (piece)}
      <g class="slide" style={moved(move)} style:transform-origin={middle(piece)}>
        <use
          class="edge slide"
          href="#face-{PIECES[piece].parts[0]}"
          stroke-width={loose ? 36 : 0}
        />
        <g style={colorsOf(rabbit.look, piece)}>
          {#each PIECES[piece].parts as name (name)}<use href="#face-{name}" />{/each}
        </g>
      </g>
    {/each}
  </svg>
  {#each spots as { piece, move, on } (piece)}
    <button
      type="button"
      class="slide"
      aria-label={PIECES[piece].name}
      aria-pressed={on}
      style="{place(...PIECES[piece].box)};{moved(move, `(100cqi / ${VIEW.width})`)}"
      onclick={() => rabbit.choose(piece)}
    ></button>
  {/each}
  {#each tags as { name, style } (name)}
    <div class="tag slide" {style}><span><i>&lt;g&gt;</i> {name}</span></div>
  {/each}
</div>

<style lang="scss">
  .rabbit-groups {
    container-type: inline-size;
    position: relative;
    inline-size: min(100%, calc(var(--token-feature-rabbit-joined) * 0.742));
    aspect-ratio: 920 / 1240;
  }

  svg {
    position: absolute;
    inset: 0;
    inline-size: 100%;
    block-size: 100%;
    overflow: visible;
  }

  .slide {
    transition: all var(--token-reference-motion-duration-slow)
      var(--token-reference-motion-easing-spring);
  }

  .ring,
  .edge {
    --fur: var(--line);
    --trim: var(--line);
    --blaze: var(--line);
    --mouth: var(--line);
    --muzzle: var(--line);

    stroke: var(--line);
    stroke-linejoin: round;
  }

  .edge {
    --line: var(--token-theme-color-art-paper);
  }

  // Around what is picked.
  .ring {
    --line: var(--token-theme-color-text-on-highlight);
  }

  button {
    position: absolute;
  }

  .tag {
    position: absolute;
    border: 3px dashed var(--token-theme-color-text-on-highlight);
    border-radius: 1rem;
    pointer-events: none;
  }

  span {
    position: absolute;
    inset: -1.125rem -1.125rem auto auto;
    padding: var(--token-reference-spacing-1) var(--token-reference-spacing-3);
    border-radius: var(--token-reference-radius-sm);
    background: var(--token-theme-color-text-on-highlight);
    color: var(--token-theme-color-art-paper);
    font-weight: var(--token-reference-typography-weight-bold);
    white-space: nowrap;
  }

  i {
    margin-inline-end: var(--token-reference-spacing-1);
    color: var(--token-theme-color-art-gold);
    font-style: normal;
  }
</style>
