<script lang="ts">
  import type { Snippet } from 'svelte';
  import Card from '$lib/components/primitives/surfaces/Card';

  /** Tools for one thing. The title says what they will change, and is read aloud when that changes. */
  type Props = {
    title: string;
    /** Beside the title. */
    actions?: Snippet;
    children: Snippet;
  };

  let { title, actions, children }: Props = $props();
</script>

<div class="tool-card">
  <Card padding="md">
    <div class="tool-card__inside">
      <div class="tool-card__top">
        <strong aria-live="polite">{title}</strong>
        {#if actions}<div class="tool-card__actions">{@render actions()}</div>{/if}
      </div>
      {@render children()}
    </div>
  </Card>
</div>

<style lang="scss">
  @use 'lib/components/primitives/root' as root;

  .tool-card {
    // A card is the same wherever it lies.
    --ring: var(--token-theme-color-text-primary);

    inline-size: 100%;
    color: var(--token-theme-color-text-primary);
    text-align: start;
  }

  .tool-card__inside {
    display: grid;
    grid-template-columns: minmax(0, 1fr);
    gap: var(--token-reference-spacing-2);
  }

  .tool-card__top {
    display: flex;
    // On a very small phone the title has a line to itself.
    flex-wrap: wrap;
    align-items: center;
    gap: var(--token-reference-spacing-2);
    min-block-size: var(--token-component-control-size);
  }

  .tool-card__actions {
    display: flex;
    gap: var(--token-reference-spacing-2);
    min-inline-size: 0;

    // Two of them share the line they end up on.
    > :global(*) {
      flex: 1 1 auto;
    }
  }

  strong {
    @include root.truncate;

    flex: 1 1 6.5rem;
    padding-inline-start: var(--token-reference-spacing-2);
    font-size: var(--token-theme-type-emphasis);
  }
</style>
