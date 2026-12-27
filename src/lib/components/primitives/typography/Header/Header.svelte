<script lang="ts">
  import type { Snippet } from 'svelte';

  type Props = {
    /** Its place in the outline. */
    level?: 1 | 2 | 3;
    /** The job it does, which decides how it looks. Sizes live in `theme.type`. */
    role?: 'hero' | 'chapter' | 'title' | 'headline' | 'name' | 'heading';
    children?: Snippet;
  };

  let { level = 2, role = 'heading', children }: Props = $props();
</script>

<svelte:element this={`h${level}`} class="header header--{role}">
  {@render children?.()}
</svelte:element>

<style lang="scss">
  .header {
    font-weight: var(--token-reference-typography-weight-bold);
    letter-spacing: var(--token-reference-typography-letter-spacing-tight);
    line-height: var(--token-reference-typography-line-height-tight);
    text-wrap: balance;
  }

  .header--hero {
    font-size: var(--token-theme-type-hero);
    letter-spacing: var(--token-reference-typography-letter-spacing-tighter);
    line-height: var(--token-reference-typography-line-height-flat);
  }

  .header--chapter {
    font-size: var(--token-theme-type-chapter);
    letter-spacing: var(--token-reference-typography-letter-spacing-close);
    line-height: 1;
  }

  .header--title {
    font-size: var(--token-theme-type-title);
  }

  .header--headline {
    font-size: var(--token-theme-type-headline);
  }

  .header--name {
    font-size: var(--token-theme-type-name);
  }

  .header--heading {
    font-size: var(--token-theme-type-heading);
    letter-spacing: var(--token-reference-typography-letter-spacing-snug);
  }
</style>
