<script module lang="ts">
  import { defineMeta } from '@storybook/addon-svelte-csf';
  import PieceCard from '$lib/components/site/landing/PieceCard';
  import RabbitPieces from '$lib/components/site/landing/RabbitPieces';
  import { StoryRabbit } from '$lib/landing/story.svelte';

  const { Story } = defineMeta({
    title: 'Site/Landing/RabbitPieces',
    component: RabbitPieces,
    tags: ['autodocs'],
    parameters: {
      layout: 'fullscreen',
      docs: {
        description: {
          component:
            'He comes apart as he scrolls into view. The card recolors or removes the picked piece.',
        },
      },
    },
  });

  const rabbit = new StoryRabbit();
</script>

<Story name="Default" asChild>
  <div
    style="display: grid; gap: 2rem; padding: 2rem; background: var(--token-theme-color-surface-inverse)"
  >
    <RabbitPieces {rabbit} />
    <div style="max-inline-size: 27.5rem"><PieceCard {rabbit} /></div>
  </div>
</Story>
