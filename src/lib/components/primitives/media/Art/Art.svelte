<script lang="ts">
  /**
   * A drawing from assets/art. The drawings live in the page's sprite, so using one a
   * second time costs a line of markup. They wear the theme's `art` colors; dress one
   * differently with `coat`.
   */
  type Props = {
    name: 'cupcake' | 'face' | 'laptop' | 'rabbit' | 'rocket' | 'sailboat' | 'toucan';
    label?: string;
    coat?: 'plain' | 'negative' | 'accent' | 'on-brand';
    /** Set one side and the other follows: "4rem", "80%". Left out, it fills its box. */
    height?: string;
  };

  let { name, label, coat = 'plain', height }: Props = $props();

  const RATIO: Partial<Record<Props['name'], string>> = {
    face: '590/790',
    laptop: '520/400',
    rabbit: '1080/1885',
  };
</script>

<svg
  class="art art--{coat}"
  style:aspect-ratio={height ? RATIO[name] : undefined}
  style:block-size={height}
  style:inline-size={height ? 'auto' : undefined}
  role={label ? 'img' : undefined}
  aria-label={label}
  aria-hidden={label ? undefined : 'true'}
>
  <use href="#{name}" />
</svg>

<style lang="scss">
  .art {
    flex: none;
    inline-size: 100%;
    block-size: 100%;
  }

  .art--on-brand {
    --trim: var(--token-theme-color-art-paper);
  }

  .art--negative {
    --fur: var(--token-theme-color-art-paper);
    --trim: var(--token-theme-color-art-ink);
    --muzzle: var(--token-theme-color-art-accent-soft);
    --eye: var(--token-theme-color-art-accent-soft);
    --smile: var(--token-theme-color-art-paper);
  }

  .art--accent {
    --fur: var(--token-theme-color-art-accent-soft);
    --trim: var(--token-theme-color-art-paper);
    --muzzle: var(--token-theme-color-art-ink);
    --eye: var(--token-theme-color-art-ink);
    --smile: var(--token-theme-color-art-paper);
  }
</style>
