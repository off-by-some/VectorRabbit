<script module lang="ts">
  /** Said large, on two lines, the second in its own color. */
  export interface TwoLines {
    first: string;
    second: string;
  }
</script>

<script lang="ts">
  import type { Snippet } from 'svelte';
  import Header from '$lib/components/primitives/typography/Header';

  /** A title and the sentence under it. */
  type Props = {
    title: string | TwoLines;
    text: string;
    /** 1 for the page's own title. */
    level?: 1 | 2;
    /** Left out, words go where the page puts them: centered in one column, or at its start. */
    align?: 'center';
    /** What comes after the words, such as buttons. */
    children?: Snippet;
  };

  let { title, text, level = 2, align, children }: Props = $props();

  const large = $derived(typeof title !== 'string');
</script>

<div class={['chapter-words', large && 'chapter-words--large', align && `chapter-words--${align}`]}>
  {#if typeof title === 'string'}
    <Header {level} role="chapter">{title}</Header>
  {:else}
    <Header {level} role="hero">{title.first}<br /><span>{title.second}</span></Header>
  {/if}
  <p>{text}</p>
  {@render children?.()}
</div>

<style lang="scss">
  @use 'environments';

  .chapter-words {
    display: grid;
    justify-items: var(--token-feature-landing-align);
    align-content: start;
    gap: var(--token-reference-spacing-5);
    text-align: var(--token-feature-landing-align);
  }

  p {
    max-inline-size: 25em;
    font-size: var(--token-theme-type-intro);
    font-weight: var(--token-reference-typography-weight-medium);
    text-wrap: pretty;
  }

  .chapter-words--center {
    justify-items: center;
    text-align: center;

    p {
      max-inline-size: 33em;
    }
  }

  span {
    color: var(--token-theme-color-text-on-brand-strong);
  }

  .chapter-words--large {
    gap: var(--token-reference-spacing-6);

    p {
      max-inline-size: 28em;
      font-size: var(--token-theme-type-lead);
    }

    @include environments.when(spread) {
      // Clear of the tail of a "y".
      gap: calc(var(--token-reference-spacing-8) + var(--token-reference-spacing-2));

      p {
        max-inline-size: 34em;
      }

      // Boxes end where the letters do, so the words start and end level with what is beside them.
      :global(h1),
      :global(h2),
      p {
        text-box: trim-both cap alphabetic;
      }

      // Large letters carry space on their left. Without it, they start where the text does.
      :global(h1),
      :global(h2) {
        margin-inline-start: -0.035em;
        line-height: 0.88;
      }
    }
  }
</style>
