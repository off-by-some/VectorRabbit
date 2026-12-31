<script lang="ts">
  import type { Snippet } from 'svelte';
  import Icon, { type IconName } from '$lib/components/primitives/media/Icon';

  type Props = {
    href?: string;
    /** One `primary` per screen; `soft` beside other controls, `raised` on a field of color. */
    variant?: 'primary' | 'soft' | 'raised' | 'quiet';
    size?: 'md' | 'lg' | 'xl';
    icon?: IconName;
    /** Puts the icon after the words. */
    trailing?: boolean;
    /** To keep a button reachable while it can't be used, pass `aria-disabled` instead. */
    disabled?: boolean;
    onclick?: (event: MouseEvent) => void;
    children?: Snippet;
    [key: string]: unknown;
  };

  let {
    href,
    variant = 'primary',
    size = 'md',
    icon,
    trailing = false,
    disabled = false,
    onclick,
    children,
    ...rest
  }: Props = $props();

  const ICON_SIZE = { md: 18, lg: 20, xl: 32 };
</script>

{#snippet symbol(name: IconName)}
  <span class={['button__icon', trailing && 'button__icon--trailing']}>
    <Icon {name} size={ICON_SIZE[size]} weight={2.8} />
  </span>
{/snippet}

<svelte:element
  this={href && !disabled ? 'a' : 'button'}
  class="button button--{variant} button--{size}"
  href={disabled ? undefined : href}
  type={href && !disabled ? undefined : 'button'}
  {disabled}
  {onclick}
  {...rest}
>
  {#if icon && !trailing}{@render symbol(
      icon,
    )}{/if}{@render children?.()}{#if icon && trailing}{@render symbol(icon)}{/if}
</svelte:element>

<style lang="scss">
  @use 'lib/components/primitives/root' as root;

  .button {
    @include root.control;

    display: flex;
    align-items: center;
    justify-content: center;
    gap: var(--token-reference-spacing-3);
    padding-inline: var(--token-reference-spacing-4);
    white-space: nowrap;
  }

  .button--lg {
    min-block-size: var(--token-component-control-size-lg);
    font-size: var(--token-theme-type-emphasis);
  }

  .button--xl {
    min-block-size: var(--token-component-control-size-xl);
    padding-inline: var(--token-reference-spacing-6);
    font-size: var(--token-theme-type-lead);
  }

  // Close enough to the last word to read as part of it.
  .button__icon--trailing {
    margin-inline: calc(-1 * var(--token-reference-spacing-1));
  }

  .button--primary {
    background: var(--token-theme-color-action-background);
    color: var(--token-theme-color-action-text);
    transition: transform var(--token-reference-motion-duration-fast);

    @include root.hover {
      transform: translateY(-2px);
    }

    &:active {
      transform: translateY(1px);
    }

    &:disabled,
    &[aria-disabled='true'] {
      background: var(--token-theme-color-action-disabled);
      color: var(--token-theme-color-text-secondary);
      cursor: default;
      transform: none;
    }

    &:not(:disabled, [aria-disabled='true']) .button__icon {
      color: var(--token-theme-color-action-icon);
    }
  }

  .button--soft {
    background: var(--token-theme-color-surface-sunken);

    &[aria-disabled='true'] {
      color: color-mix(in srgb, currentcolor 45%, transparent);
      cursor: default;
    }
  }

  .button--raised {
    background: var(--token-theme-color-surface-raised);
    color: var(--token-theme-color-text-primary);
  }

  .button--raised,
  .button--soft,
  .button--quiet {
    @include root.hover {
      background: var(--token-theme-color-surface-hover);
    }
  }
</style>
