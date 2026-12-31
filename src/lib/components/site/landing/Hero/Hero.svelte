<script lang="ts">
  import type { Snippet } from 'svelte';
  import Header from '$lib/components/primitives/typography/Header';

  type Props = { title: string[]; text: string; children?: Snippet };

  let { title, text, children }: Props = $props();
</script>

<section class="hero">
  <div class="hero__words">
    <Header level={1} role="hero">{title[0]}<br /><span>{title[1]}</span></Header>
    <p>{text}</p>
  </div>
  <div class="hero__action">{@render children?.()}</div>
</section>

<style lang="scss">
  @use 'lib/components/primitives/root' as root;
  @use 'environments';

  .hero {
    @include root.band;

    display: grid;
    grid-template-columns: var(--token-feature-landing-hero);
    justify-items: var(--token-feature-landing-align);
    gap: var(--token-feature-landing-gap);
    padding-block: var(--token-reference-spacing-5) var(--token-reference-spacing-6);
    background: var(--token-theme-color-surface-brand);
    color: var(--token-theme-color-text-on-brand);
    text-align: var(--token-feature-landing-align);
  }

  .hero__words {
    display: grid;
    justify-items: var(--token-feature-landing-align);
    // The headline starts level with the card, and the last line ends level with it.
    align-content: space-between;
    gap: var(--token-reference-spacing-6);
  }

  span {
    color: var(--token-theme-color-text-on-brand-strong);
  }

  p {
    max-inline-size: 28em;
    font-size: var(--token-theme-type-lead);
    font-weight: var(--token-reference-typography-weight-medium);
    text-wrap: pretty;
  }

  .hero__action {
    inline-size: min(100%, var(--token-feature-landing-chooser));
  }

  @include environments.when(spread) {
    // Boxes end where the letters do, so the words start and end level with the card.
    .hero__words :global(h1),
    p {
      text-box: trim-both cap alphabetic;
    }

    // Large letters carry space on their left. Without it, they start where the text does.
    .hero__words :global(h1) {
      margin-inline-start: -0.035em;
      line-height: 0.88;
    }

    // Two lines, which keeps the card the taller of the two.
    p {
      max-inline-size: 34em;
    }
  }

  @include environments.when(low) {
    .hero {
      padding-block: var(--token-reference-spacing-1) var(--token-reference-spacing-2);
    }

    .hero__words {
      gap: var(--token-reference-spacing-3);
    }
  }
</style>
