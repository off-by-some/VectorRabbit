<script lang="ts">
  import type { Snippet } from 'svelte';
  import VisuallyHidden from '$lib/components/primitives/accessibility/VisuallyHidden';
  import Icon from '$lib/components/primitives/media/Icon';
  import Wordmark from '$lib/components/site/page/Wordmark';

  type Props = {
    /** What comes before the heart, and after it. */
    crafted: string;
    by: string;
    author: { name: string; href: string };
    /** What comes before the name of the license. */
    free: string;
    license: string;
    /** To the license. */
    href: string;
    /** Stands in for the face in the wordmark. */
    mark?: Snippet;
  };

  let { crafted, by, author, free, license, href, mark }: Props = $props();
</script>

<footer>
  <Wordmark size="sm" {mark} />
  <div>
    <p>
      {crafted}
      <span class="heart">
        <Icon name="heart" size={17} /><VisuallyHidden>love</VisuallyHidden>
      </span>
      {by} <a class="author" href={author.href}>{author.name}</a>
    </p>
    <p>{free} <a class="license" {href}>{license}</a></p>
  </div>
</footer>

<style lang="scss">
  @use 'lib/components/primitives/root' as root;
  @use 'environments';

  footer {
    @include root.band;

    display: flex;
    flex-wrap: wrap;
    align-items: center;
    justify-content: var(--token-theme-layout-spread);
    gap: var(--token-reference-spacing-4) var(--token-reference-spacing-6);
    padding-block: var(--token-reference-spacing-6);
    background: var(--token-theme-color-surface-inverse);
    color: var(--token-theme-color-text-inverse);
    text-align: center;
  }

  footer :global(:focus-visible) {
    outline-color: currentcolor;
  }

  div {
    display: flex;
    flex-wrap: wrap;
    justify-content: center;
    gap: var(--token-reference-spacing-1) var(--token-reference-spacing-4);
    // Supporting text, in the brand guide's words.
    font-size: var(--token-theme-type-detail);
  }

  // A dot between the two, where they share a line.
  @include environments.when(wide) {
    p + p::before {
      content: '';
      display: inline-block;
      inline-size: 0.25rem;
      aspect-ratio: 1;
      margin-inline-end: var(--token-reference-spacing-4);
      border-radius: var(--token-reference-radius-full);
      background: var(--token-theme-color-text-on-soil-soft);
      vertical-align: 0.2em;
    }
  }

  p {
    text-wrap: balance;
  }

  .heart {
    position: relative;
    display: inline-block;
    color: var(--token-theme-color-art-accent);
    vertical-align: -0.2em;

    :global(svg) {
      display: block;
    }
  }

  a {
    text-underline-offset: 0.2em;

    @include root.hover {
      text-decoration: underline;
    }
  }

  .author {
    font-weight: var(--token-reference-typography-weight-bold);
  }

  .license {
    color: var(--token-theme-color-art-gold);
    white-space: nowrap;
    text-decoration: underline;
  }
</style>
