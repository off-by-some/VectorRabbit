<script lang="ts">
  import type { Snippet } from 'svelte';
  import Header from '$lib/components/primitives/typography/Header';

  /** A notebook cover: a name at the top, a picture filling the rest. */
  type Props = {
    name: string;
    /** The cover. Left out, it is blank paper. */
    color?: string;
    /** The cover needs light lettering. */
    dark?: boolean;
    href?: string;
    onclick?: () => void;
    children?: Snippet;
  };

  let { name, color, dark = false, href, onclick, children }: Props = $props();
</script>

<svelte:element
  this={href ? 'a' : 'button'}
  class={['book', color ? dark && 'book--dark' : 'book--blank']}
  {href}
  type={href ? undefined : 'button'}
  role={href ? undefined : 'button'}
  {onclick}
  style:--book-color={color}
>
  <span class="book__name"><Header level={3} role="name">{name}</Header></span>
  <span class="book__picture">{@render children?.()}</span>
</svelte:element>

<style lang="scss">
  .book {
    position: relative;
    display: grid;
    grid-template-rows: minmax(0, 2fr) minmax(0, 3fr);
    inline-size: 100%;
    aspect-ratio: 4 / 5;
    overflow: hidden;
    border-radius: var(--token-reference-radius-xs) var(--token-reference-radius-lg)
      var(--token-reference-radius-lg) var(--token-reference-radius-xs);
    background: var(--book-color);
    // A cover's lettering goes by the cover's color, whatever the theme.
    color: var(--token-theme-color-marks-handle);
    text-align: start;
    transition: transform var(--token-reference-motion-duration-normal)
      var(--token-reference-motion-easing-spring);

    &:hover {
      transform: translateY(-0.375rem) rotate(-1.5deg);
    }

    // The spine.
    &::before {
      content: '';
      position: absolute;
      z-index: 1;
      inset: 0 auto 0 0;
      inline-size: 0.75rem;
      background: color-mix(in srgb, var(--token-theme-color-marks-handle) 16%, transparent);
    }
  }

  .book--dark {
    color: var(--token-theme-color-marks-halo);
  }

  .book--blank {
    background: var(--token-theme-color-surface-raised);
    box-shadow: inset 0 0 0 1px var(--token-theme-color-border-default);
    color: var(--token-theme-color-text-primary);
  }

  .book__name {
    padding: var(--token-reference-spacing-5) var(--token-reference-spacing-4) 0
      var(--token-reference-spacing-8);
    overflow: hidden;
    overflow-wrap: anywhere;
  }

  .book__picture {
    display: grid;
    min-block-size: 0;
  }
</style>
