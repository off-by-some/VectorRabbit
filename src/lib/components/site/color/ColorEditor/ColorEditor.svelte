<script module lang="ts">
  /** Taking a color from the picture itself. */
  export interface Sampler {
    active: boolean;
    toggle: () => void;
  }
</script>

<script lang="ts">
  import type { Snippet } from 'svelte';
  import IconButton from '$lib/components/primitives/actions/IconButton';
  import Swatch from '$lib/components/primitives/forms/Swatch';
  import TextField from '$lib/components/primitives/forms/TextField';
  import { readHex } from '$lib/editing/palette.js';

  /** Changes one color, three ways: the system picker, a hex code, or the picture itself. */
  type Props = {
    color: string;
    /** Several colors at once: the field says so until one is chosen for all of them. */
    mixed?: boolean;
    disabled?: boolean;
    /** Left out where there is no picture to take one from. */
    sampler?: Sampler;
    /** While a picker is dragged, or a code typed. Null when it isn't a color yet. */
    onmix: (hex: string | null) => void;
    /** Settled on. */
    onset: (hex: string) => void;
    /** Another control beside these. */
    children?: Snippet;
  };

  let { color, mixed = false, disabled = false, sampler, onmix, onset, children }: Props = $props();

  let latest = '';
  let invalid = $state(false);
</script>

<div class="color-editor">
  <span>
    <Swatch
      label="Color picker"
      {color}
      {disabled}
      onmix={(hex) => onmix((latest = hex))}
      onmixed={() => onset(latest || color)}
    />
  </span>
  <TextField
    label="Hex code"
    value={mixed || disabled ? '' : color}
    placeholder={disabled ? '' : 'Mixed'}
    {disabled}
    {invalid}
    oninput={(text) => {
      invalid = false;
      onmix(readHex(text));
    }}
    onchange={(text) => {
      const hex = readHex(text);
      invalid = !hex && !!text;
      if (hex) onset(hex);
    }}
  />
  {#if sampler}<IconButton
      icon="eyedropper"
      variant="raised"
      tip="end"
      label="Copy a color from the picture"
      pressed={sampler.active}
      {disabled}
      onclick={sampler.toggle}
    />{/if}
  {@render children?.()}
</div>

<style lang="scss">
  .color-editor {
    --swatch-size: var(--token-component-control-size);

    display: grid;
    // The code is seven characters; its field stops growing once they have room.
    grid-template-columns: 3.25rem minmax(0, 14rem);
    grid-auto-columns: auto;
    grid-auto-flow: column;
    justify-content: start;
    gap: var(--token-reference-spacing-2);
  }
</style>
