<script lang="ts">
  import type { Snippet } from 'svelte';
  import Header from '$lib/components/primitives/typography/Header';

  type Props = {
    title: string;
    /** Beside the title. Its room is always kept, so the title never moves. */
    control?: Snippet;
    /** Quiet text under the controls. */
    note?: string;
    children?: Snippet;
  };

  let { title, control, note, children }: Props = $props();
</script>

<section class="panel-section" aria-label={title}>
  <div class="panel-section__title">
    <Header>{title}</Header>
    {@render control?.()}
  </div>
  {@render children?.()}
  {#if note}<p>{note}</p>{/if}
</section>

<style lang="scss">
  .panel-section {
    display: grid;
    grid-template-columns: minmax(0, 1fr);
    gap: var(--token-reference-spacing-3);
    padding: var(--token-reference-spacing-2) var(--token-reference-spacing-6)
      var(--token-reference-spacing-5);
    font-size: var(--token-theme-type-detail);
  }

  :global(.panel-section) + .panel-section {
    border-block-start: 1px solid var(--token-theme-color-border-default);
  }

  .panel-section__title {
    display: flex;
    align-items: center;
    justify-content: space-between;
    min-block-size: var(--token-component-control-size);
  }

  p {
    color: var(--token-theme-color-text-secondary);
  }
</style>
