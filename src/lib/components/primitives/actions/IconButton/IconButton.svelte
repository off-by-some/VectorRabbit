<script lang="ts">
  import Icon, { type IconName } from '$lib/components/primitives/media/Icon';
  import { keysText } from '$lib/utils/platform';

  type Props = {
    icon: IconName;
    /** Read aloud, and shown as the tip. */
    label: string;
    /** "Mod G", spelled for the visitor's keyboard in the tip. */
    keys?: string;
    variant?: 'quiet' | 'soft' | 'raised';
    /** Set it to make this a toggle. */
    pressed?: boolean;
    /** Stays reachable, so its tip can still be read. */
    disabled?: boolean;
    /** Where the tip goes: under the button, along either edge, or above it. */
    tip?: 'center' | 'start' | 'end' | 'above' | 'none';
    iconSize?: number;
    onclick?: (event: MouseEvent) => void;
    [key: string]: unknown;
  };

  let {
    icon,
    label,
    keys,
    variant = 'quiet',
    pressed,
    disabled = false,
    tip = 'center',
    iconSize = 20,
    onclick,
    ...rest
  }: Props = $props();

  /** Once pressed, the tip has done its job, and would cover what the button has to say. */
  let used = $state(false);
</script>

<button
  type="button"
  class={['icon-button', `icon-button--${variant}`, `icon-button--tip-${used ? 'none' : tip}`]}
  aria-label={label}
  aria-pressed={pressed}
  aria-disabled={disabled || undefined}
  data-tip={keys ? `${label}  ${keysText(keys)}` : label}
  onclick={(event) => {
    if (disabled) return;
    used = true;
    onclick?.(event);
  }}
  onpointerleave={() => (used = false)}
  onblur={() => (used = false)}
  {...rest}
>
  <Icon name={icon} size={iconSize} />
</button>

<style lang="scss">
  @use 'lib/components/primitives/root' as root;

  .icon-button {
    @include root.control;

    position: relative;
    display: grid;
    place-items: center;
    flex: none;
    inline-size: var(--token-component-control-size);

    transition: background-color var(--token-reference-motion-duration-fast);

    @include root.hover {
      background: var(--token-theme-color-surface-hover);
    }

    &[aria-pressed='true'] {
      background: var(--token-theme-color-action-background);
      color: var(--token-theme-color-action-text);
    }

    &[aria-disabled='true'] {
      color: color-mix(in srgb, currentColor 30%, transparent);
      cursor: default;
    }

    &::after {
      content: attr(data-tip);
      position: absolute;
      z-index: var(--token-reference-layer-popover);
      inset-block-start: calc(100% + var(--token-reference-spacing-2));
      padding: var(--token-reference-spacing-1) var(--token-reference-spacing-3);
      border-radius: var(--token-reference-radius-sm);
      background: var(--token-theme-color-surface-inverse);
      color: var(--token-theme-color-text-inverse);
      font-size: var(--token-theme-type-caption);
      font-weight: var(--token-reference-typography-weight-medium);
      white-space: pre;
      pointer-events: none;
      opacity: 0;
    }

    &:focus-visible::after {
      opacity: 1;
    }

    @media (hover: hover) {
      &:hover::after {
        opacity: 1;
        transition: opacity var(--token-reference-motion-duration-fast) 300ms;
      }
    }
  }

  .icon-button--soft {
    background: var(--token-theme-color-surface-sunken);
  }

  .icon-button--raised {
    background: var(--token-theme-color-surface-raised);
  }

  .icon-button--tip-start::after {
    inset-inline-start: 0;
  }

  .icon-button--tip-end::after {
    inset-inline-end: 0;
  }

  .icon-button--tip-above::after {
    inset-block: auto calc(100% + var(--token-reference-spacing-2));
  }

  .icon-button--tip-none::after {
    content: none;
  }
</style>
