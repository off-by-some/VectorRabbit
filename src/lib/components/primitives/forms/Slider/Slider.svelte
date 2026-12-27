<script lang="ts">
  type Props = {
    label: string;
    value: number;
    min?: number;
    max?: number;
    step?: number;
    /** Read aloud in place of the bare number. */
    valueText?: string;
    /** While dragging. */
    oninput?: (value: number) => void;
    /** When let go. */
    onchange?: (value: number) => void;
  };

  let {
    label,
    value,
    min = 0,
    max = 100,
    step = 1,
    valueText,
    oninput,
    onchange,
  }: Props = $props();

  const read = (event: Event) => (event.currentTarget as HTMLInputElement).valueAsNumber;
</script>

<input
  class="slider"
  type="range"
  aria-label={label}
  aria-valuetext={valueText}
  {min}
  {max}
  {step}
  {value}
  style:--slider-part="{((value - min) / (max - min)) * 100}%"
  oninput={(event) => oninput?.(read(event))}
  onchange={(event) => onchange?.(read(event))}
/>

<style lang="scss">
  @mixin track {
    block-size: 0.25rem;
    border-radius: var(--token-reference-radius-xs);
    background: linear-gradient(var(--token-theme-color-accent), var(--token-theme-color-accent))
      0 / var(--slider-part) 100% no-repeat var(--token-theme-color-border-default);
  }

  @mixin thumb($size) {
    inline-size: $size;
    block-size: $size;
    border-radius: var(--token-reference-radius-xs);
    background: var(--token-theme-color-accent);
    border: 0.1875rem solid var(--token-theme-color-surface-raised);
    box-shadow: 0 0 0 1.5px var(--token-theme-color-text-primary);
  }

  .slider {
    appearance: none;
    inline-size: 100%;
    min-inline-size: 0;
    block-size: var(--token-component-control-size);
    cursor: pointer;
    touch-action: pan-y;

    &::-webkit-slider-runnable-track {
      @include track;
    }

    &::-moz-range-track {
      @include track;
    }

    &::-webkit-slider-thumb {
      @include thumb(1.375rem);

      appearance: none;
      margin-block-start: -0.5625rem;
    }

    &::-moz-range-thumb {
      @include thumb(1.375rem);
    }
  }
</style>
