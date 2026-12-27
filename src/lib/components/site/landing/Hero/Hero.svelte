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
    grid-template-columns: var(--token-feature-landing-columns);
    align-items: center;
    justify-items: var(--token-feature-landing-align);
    gap: var(--token-feature-landing-gap);
    padding-block: var(--token-reference-spacing-6);
    background: var(--token-theme-color-surface-brand);
    color: var(--token-theme-color-text-on-brand);
    text-align: var(--token-feature-landing-align);
  }

  .hero__words {
    display: grid;
    justify-items: var(--token-feature-landing-align);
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

  @include environments.when(low) {
    .hero {
      padding-block: var(--token-reference-spacing-1) var(--token-reference-spacing-2);
    }

    .hero__words {
      gap: var(--token-reference-spacing-3);
    }
  }
</style>
