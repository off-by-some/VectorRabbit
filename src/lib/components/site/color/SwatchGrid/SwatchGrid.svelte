<script module lang="ts">
  export interface Pan {
    hex: string;
    alpha?: number;
    /** Shown in place of the color. */
    gradient?: string;
    /** Left out, it goes by its number. */
    name?: string;
  }
  export interface Mixer {
    /** While a color is looked for. */
    onmix: (hex: string) => void;
    /** Once it is found. */
    onmixed: () => void;
  }
</script>

<script lang="ts">
  import Swatch from '$lib/components/primitives/forms/Swatch';
  import { fromHex, toLab } from '$lib/editing/palette.js';

  /** Pans of color to pick from. Room for two rows is always kept, so a few more or less
   *  never move what is underneath. Or a single `line` of them, which scrolls. */
  type Props = {
    colors: readonly Pan[];
    chosen?: number;
    /** Show the number keys that pick them. */
    numbered?: boolean;
    /** Two rows are always kept in a `grid`, a `row` is one, and a `line` is one that scrolls. */
    layout?: 'grid' | 'row' | 'line';
    disabled?: boolean;
    onpick: (index: number) => void;
    /** Pointed at with a mouse; null when it leaves. */
    onhover?: (index: number | null) => void;
    /** Adds a pan for mixing any other color. */
    mixer?: Mixer;
  };

  let {
    colors,
    chosen = -1,
    numbered = false,
    layout = 'grid',
    disabled = false,
    onpick,
    onhover,
    mixer,
  }: Props = $props();

  const isPale = (hex: string) => toLab(fromHex(hex))[0] > 62;
</script>

<!-- svelte-ignore a11y_no_static_element_interactions -->
<div class={['swatch-grid', `swatch-grid--${layout}`]} onpointerleave={() => onhover?.(null)}>
  {#each colors as { hex, alpha, gradient, name }, i (i)}
    <span class={gradient ? 'shaded' : isPale(hex) ? 'pale' : 'deep'}>
      <Swatch
        color={hex}
        {alpha}
        image={gradient}
        {disabled}
        label={name ?? `Color ${i + 1}, ${gradient ? 'gradient' : hex}`}
        pressed={i === chosen}
        onpointerenter={(event: PointerEvent) => event.pointerType === 'mouse' && onhover?.(i)}
        onpick={() => onpick(i)}
      >
        {#if numbered}<b>{i + 1}</b>{/if}
      </Swatch>
    </span>
  {/each}
  {#if mixer}
    <Swatch
      label="Any other color"
      color={colors[chosen]?.hex ?? '#ee5c50'}
      image="conic-gradient(#ee5c50, #e9af48, #55afa0, #4c9cc9, #7a7be0, #ec7f98, #ee5c50)"
      {disabled}
      onmix={mixer.onmix}
      onmixed={mixer.onmixed}
    />
  {/if}
</div>

<style lang="scss">
  .swatch-grid {
    display: grid;
    grid-template-columns: repeat(var(--token-component-swatch-columns), minmax(0, 1fr));
    grid-auto-rows: var(--token-component-swatch-size);
    align-content: start;
    gap: var(--token-reference-spacing-2);
    min-block-size: calc(2 * var(--token-component-swatch-size) + var(--token-reference-spacing-2));
  }

  .swatch-grid--row {
    grid-auto-flow: column;
    grid-auto-columns: minmax(0, 1fr);
    grid-template-columns: none;
    min-block-size: 0;
  }

  .swatch-grid--line {
    display: flex;
    min-block-size: 0;
    // Room for the ring around the chosen one, which would be cut off.
    padding: var(--token-reference-spacing-2);
    margin: calc(-1 * var(--token-reference-spacing-2));
    overflow-x: auto;
    scrollbar-width: none;
    touch-action: pan-x;

    span {
      flex: none;
      inline-size: var(--token-component-swatch-size);
    }
  }

  // Numbers go by the color they sit on, whatever the theme.
  .pale {
    color: var(--token-theme-color-marks-handle);
  }

  .deep {
    color: var(--token-theme-color-marks-halo);
  }

  // No single color to go by.
  .shaded b {
    min-inline-size: 1.25rem;
    border-radius: var(--token-reference-radius-xs);
    background: color-mix(in srgb, var(--token-theme-color-marks-halo) 88%, transparent);
    color: var(--token-theme-color-marks-handle);
  }
</style>
