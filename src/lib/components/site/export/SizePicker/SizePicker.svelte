<script lang="ts" module>
  export type SizeName = 'original' | 'double' | '4k' | 'custom';
</script>

<script lang="ts">
  import Segmented from '$lib/components/primitives/forms/Segmented';
  import TextField from '$lib/components/primitives/forms/TextField';
  import PanelSection from '$lib/components/primitives/layout/PanelSection';

  type Props = {
    value: SizeName;
    width: number;
    height: number;
    note: string;
    onchange: (size: SizeName) => void;
    onwidth: (width: number) => void;
  };

  let { value, width, height, note, onchange, onwidth }: Props = $props();

  const SIZES = [
    { value: 'original', label: 'Original' },
    { value: 'double', label: '2×' },
    { value: '4k', label: '4K' },
    { value: 'custom', label: 'Custom' },
  ] as const;
</script>

<PanelSection title="Size" {note}>
  <Segmented label="Size" {value} options={SIZES} {onchange} />
  {#if value === 'custom'}
    <div class="size-picker__width">
      Width
      <TextField
        label="Width in pixels"
        inputmode="numeric"
        value={String(width)}
        oninput={(text) => Number(text) > 0 && onwidth(Math.round(Number(text)))}
      />
      pixels
    </div>
  {/if}
  <strong>{width.toLocaleString('en')} × {height.toLocaleString('en')} pixels</strong>
</PanelSection>

<style lang="scss">
  .size-picker__width {
    display: flex;
    align-items: center;
    gap: var(--token-reference-spacing-3);
    font-weight: var(--token-reference-typography-weight-medium);
  }

  strong {
    margin-block-end: calc(-1 * var(--token-reference-spacing-2));
  }
</style>
