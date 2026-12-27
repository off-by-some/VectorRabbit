<script lang="ts">
  import Button from '$lib/components/primitives/actions/Button';
  import Swatch from '$lib/components/primitives/forms/Swatch';
  import Card from '$lib/components/primitives/surfaces/Card';
  import { PAINTS, PIECES } from '$lib/landing/rabbit';
  import type { StoryRabbit } from '$lib/landing/story.svelte';

  /** What can be done with the picked piece. */
  type Props = { rabbit: StoryRabbit };

  let { rabbit }: Props = $props();
</script>

<Card padding="md">
  <div class="piece-card">
    <strong aria-live="polite">{PIECES[rabbit.selected].name}</strong>
    <Button variant="quiet" icon={rabbit.removed ? 'undo' : 'bin'} onclick={rabbit.toggleRemoved}>
      {rabbit.removed ? 'Put back' : 'Remove'}
    </Button>
    <div class="piece-card__colors" role="group" aria-label="Colors">
      {#each PAINTS as { label, color } (color)}
        <Swatch
          {label}
          {color}
          pressed={color === rabbit.color}
          onpick={() => rabbit.recolor(color)}
        />
      {/each}
    </div>
  </div>
</Card>

<style lang="scss">
  .piece-card {
    display: grid;
    grid-template-columns: minmax(0, 1fr) auto;
    align-items: center;
    gap: var(--token-reference-spacing-2);
    color: var(--token-theme-color-text-primary);
    text-align: start;
  }

  strong {
    padding-inline-start: var(--token-reference-spacing-2);
    font-size: var(--token-theme-type-emphasis);
  }

  .piece-card__colors {
    --swatch-size: 3rem;

    grid-column: 1 / -1;
    display: grid;
    grid-template-columns: repeat(6, minmax(0, 1fr));
    gap: var(--token-reference-spacing-2);
    padding: var(--token-reference-spacing-1) var(--token-reference-spacing-2)
      var(--token-reference-spacing-2);
  }
</style>
