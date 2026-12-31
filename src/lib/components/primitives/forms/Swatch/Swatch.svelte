<script lang="ts">
  import type { Snippet } from 'svelte';

  /** A pan of color. Give it `onpick` for a button, or `onmix` for the system color picker. */
  type Props = {
    /** Any CSS color. */
    color: string;
    /** Shown in its place: a CSS image, such as a gradient. */
    image?: string;
    round?: boolean;
    label: string;
    pressed?: boolean;
    /** 0 to 1. See-through colors show a checkerboard. */
    alpha?: number;
    onpick?: () => void;
    onmix?: (color: string) => void;
    onmixed?: () => void;
    disabled?: boolean;
    children?: Snippet;
    [key: string]: unknown;
  };

  let {
    color,
    image,
    round = false,
    label,
    pressed,
    alpha = 1,
    onpick,
    onmix,
    onmixed,
    disabled = false,
    children,
    ...rest
  }: Props = $props();
</script>

{#if onmix}
  <label class="swatch" style:--swatch={color} style:--swatch-image={image}>
    <input
      type="color"
      aria-label={label}
      {disabled}
      value={color}
      oninput={(event) => onmix(event.currentTarget.value)}
      onchange={() => onmixed?.()}
    />
  </label>
{:else}
  <button
    type="button"
    class={['swatch', round && 'swatch--round']}
    aria-label={label}
    aria-pressed={pressed}
    {disabled}
    style:--swatch={color}
    style:--swatch-image={image}
    style:--swatch-alpha="{alpha * 100}%"
    onclick={onpick}
    {...rest}
  >
    {@render children?.()}
  </button>
{/if}

<style lang="scss">
  .swatch {
    --mixed: color-mix(in srgb, var(--swatch) var(--swatch-alpha, 100%), transparent);

    position: relative;
    display: grid;
    place-items: center;
    inline-size: var(--swatch-width, 100%);
    block-size: var(--swatch-size, var(--token-component-swatch-size));
    flex: none;
    border: 1px solid var(--token-theme-color-border-swatch);
    border-radius: var(--token-reference-radius-md);
    background:
      var(--swatch-image, linear-gradient(var(--mixed), var(--mixed))),
      repeating-conic-gradient(
          var(--token-theme-color-transparency-dark) 0 25%,
          var(--token-theme-color-transparency-light) 0 50%
        )
        0 0 / 0.875rem 0.875rem;
    font-size: var(--token-theme-type-caption);
    font-weight: var(--token-reference-typography-weight-bold);
    cursor: pointer;

    &:disabled,
    &:has(:disabled) {
      opacity: 0.5;
      cursor: default;
    }

    &[aria-pressed='true'] {
      box-shadow:
        0 0 0 0.1875rem var(--token-theme-color-surface-raised),
        0 0 0 0.375rem var(--token-theme-color-text-primary);
    }

    &:has(:focus-visible) {
      outline: var(--token-theme-focus-outline);
    }
  }

  .swatch--round {
    border-radius: var(--token-reference-radius-full);
  }

  input {
    position: absolute;
    inset: 0;
    inline-size: 100%;
    block-size: 100%;
    opacity: 0;
    cursor: pointer;
  }
</style>
