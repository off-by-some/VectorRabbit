<script lang="ts">
  import type { Snippet } from 'svelte';
  import Wordmark from '$lib/components/site/page/Wordmark';

  type Props = {
    text: string;
    license: string;
    href: string;
    /** Stands in for the face in the wordmark. */
    mark?: Snippet;
  };

  let { text, license, href, mark }: Props = $props();
</script>

<footer>
  <Wordmark size="sm" {mark} />
  <span>{text} <a {href}>{license}</a></span>
</footer>

<style lang="scss">
  @use 'lib/components/primitives/root' as root;

  footer {
    @include root.band;

    display: flex;
    flex-wrap: wrap;
    align-items: center;
    justify-content: var(--token-theme-layout-spread);
    gap: var(--token-reference-spacing-1) var(--token-reference-spacing-6);
    padding-block: var(--token-reference-spacing-6);
    background: var(--token-theme-color-surface-inverse);
    color: var(--token-theme-color-text-inverse);
    text-align: center;
  }

  footer :global(:focus-visible) {
    outline-color: currentcolor;
  }

  span {
    color: var(--token-theme-color-text-on-soil-soft);
  }

  a {
    text-decoration: underline;
    text-underline-offset: 0.2em;
  }
</style>
