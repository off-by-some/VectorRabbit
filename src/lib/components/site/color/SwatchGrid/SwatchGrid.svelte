<script lang="ts">
  import Swatch from '$lib/components/primitives/forms/Swatch';
  import { fromHex, toLab } from '$lib/editing/palette.js';

  /** Pans of color to pick from. Room for two rows is always kept, so a few more or less
   *  never move what is underneath. */
  type Props = {
    colors: { hex: string; alpha?: number }[];
    chosen?: number;
    /** Show the number keys that pick them. */
    numbered?: boolean;
    disabled?: boolean;
    onpick: (index: number) => void;
    /** Pointed at with a mouse; null when it leaves. */
    onhover?: (index: number | null) => void;
  };

  let {
    colors,
    chosen = -1,
    numbered = false,
    disabled = false,
    onpick,
    onhover,
  }: Props = $props();

  const isPale = (hex: string) => toLab(fromHex(hex))[0] > 62;
</script>

<!-- svelte-ignore a11y_no_static_element_interactions -->
<div class="swatch-grid" onpointerleave={() => onhover?.(null)}>
  {#each colors as { hex, alpha }, i (i)}
    <span class={isPale(hex) ? 'pale' : 'deep'}>
      <Swatch
        color={hex}
        {alpha}
        {disabled}
        label="Color {i + 1}, {hex}"
        pressed={i === chosen}
        onpointerenter={(event: PointerEvent) => event.pointerType === 'mouse' && onhover?.(i)}
        onpick={() => onpick(i)}
      >
        {numbered ? i + 1 : ''}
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

  // Numbers go by the color they sit on, whatever the theme.
  .pale {
    color: var(--token-theme-color-marks-handle);
  }

  .deep {
    color: var(--token-theme-color-marks-halo);
  }
</style>
