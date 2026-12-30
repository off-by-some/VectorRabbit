<script lang="ts">
  import Swatch from '$lib/components/primitives/forms/Swatch';
  import { fromHex, toLab } from '$lib/editing/palette.js';

  /** Pans of color to pick from. Room for two rows is always kept, so a few more or less
   *  never move what is underneath. Or a single `line` of them, which scrolls. */
  type Props = {
    colors: { hex: string; alpha?: number; gradient?: string }[];
    chosen?: number;
    /** Show the number keys that pick them. */
    numbered?: boolean;
    line?: boolean;
    disabled?: boolean;
    onpick: (index: number) => void;
    /** Pointed at with a mouse; null when it leaves. */
    onhover?: (index: number | null) => void;
  };

  let {
    colors,
    chosen = -1,
    numbered = false,
    line = false,
    disabled = false,
    onpick,
    onhover,
  }: Props = $props();

  const isPale = (hex: string) => toLab(fromHex(hex))[0] > 62;
</script>

<!-- svelte-ignore a11y_no_static_element_interactions -->
<div class={['swatch-grid', line && 'swatch-grid--line']} onpointerleave={() => onhover?.(null)}>
  {#each colors as { hex, alpha, gradient }, i (i)}
    <span class={gradient ? 'shaded' : isPale(hex) ? 'pale' : 'deep'}>
      <Swatch
        color={hex}
        {alpha}
        image={gradient}
        {disabled}
        label="Color {i + 1}, {gradient ? 'gradient' : hex}"
        pressed={i === chosen}
        onpointerenter={(event: PointerEvent) => event.pointerType === 'mouse' && onhover?.(i)}
        onpick={() => onpick(i)}
      >
        {#if numbered}<b>{i + 1}</b>{/if}
      </Swatch>
    </span>
  {/each}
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
