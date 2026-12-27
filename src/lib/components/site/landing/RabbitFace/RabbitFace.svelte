<script lang="ts">
  import { colorsOf, PIECES, type Look, type Piece } from '$lib/landing/rabbit';

  /**
   * The visitor's rabbit, in the colors they gave it, with a white edge like a sticker's.
   * `pixels` is the same face on a coarse grid.
   */
  type Props = {
    look: Look;
    pieces: Piece[];
    drawing?: 'face' | 'pixels';
    /** How wide the edge is, in the drawing's units. */
    edge?: number;
    label?: string;
    viewBox?: string;
    [key: string]: unknown;
  };

  let {
    look,
    pieces,
    drawing = 'face',
    edge = 46,
    label,
    viewBox = '50 170 610 810',
    ...rest
  }: Props = $props();

  // On the grid, only the outside of the face has an edge of its own.
  const EDGED: Piece[] = ['ear-left', 'ear-right', 'head'];
</script>

<svg
  {viewBox}
  role={label ? 'img' : undefined}
  aria-label={label}
  aria-hidden={label ? undefined : 'true'}
  shape-rendering={drawing === 'pixels' ? 'crispEdges' : undefined}
  {...rest}
>
  {#if drawing === 'pixels'}
    {#each EDGED.filter((piece) => pieces.includes(piece)) as piece (piece)}
      <use href="#pixels-edge-{piece}" />
    {/each}
  {:else if edge}
    <g class="edge" stroke-width={edge} stroke-linejoin="round">
      {#each pieces as piece (piece)}<use href="#face-{PIECES[piece].parts[0]}" />{/each}
    </g>
  {/if}
  {#each pieces as piece (piece)}
    <g style={colorsOf(look, piece)}>
      {#each PIECES[piece].parts as part (part)}<use href="#{drawing}-{part}" />{/each}
    </g>
  {/each}
</svg>

<style lang="scss">
  svg {
    inline-size: 100%;
    block-size: 100%;
  }

  // Every color the drawing reads, turned to paper.
  .edge {
    --fur: var(--token-theme-color-art-paper);
    --trim: var(--token-theme-color-art-paper);
    --blaze: var(--token-theme-color-art-paper);
    --mouth: var(--token-theme-color-art-paper);
    --muzzle: var(--token-theme-color-art-paper);

    stroke: var(--token-theme-color-art-paper);
  }
</style>
