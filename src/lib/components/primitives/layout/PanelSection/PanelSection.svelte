<script lang="ts">
  import type { Snippet } from 'svelte';
  import type { Attachment } from 'svelte/attachments';
  import Header from '$lib/components/primitives/typography/Header';

  type Props = {
    title: string;
    /** Beside the title. Its room is always kept, so the title never moves. */
    control?: Snippet;
    /** Makes the title something to hold, for a panel that can be swiped away. */
    grip?: Attachment<HTMLElement>;
    /** Quiet text under the controls. */
    note?: string;
    children?: Snippet;
  };

  let { title, control, grip, note, children }: Props = $props();
</script>

<section class="panel-section" aria-label={title}>
  <div class={['panel-section__title', grip && 'panel-section__title--grip']} {@attach grip}>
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

  .panel-section__title--grip {
    touch-action: none;
  }

  p {
    color: var(--token-theme-color-text-secondary);
  }
</style>
