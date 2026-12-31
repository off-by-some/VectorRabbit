<script module lang="ts">
  import { defineMeta } from '@storybook/addon-svelte-csf';
  import RabbitPicture from '$lib/components/site/landing/RabbitPicture';
  import Tiles from '$lib/components/site/landing/Tiles';
  import { PALETTES, RABBITS } from '$lib/landing/pictures';
  import { drawingOf } from '$lib/landing/story.svelte';

  const { Story } = defineMeta({
    title: 'Site/Landing/Tiles',
    component: Tiles,
    tags: ['autodocs'],
    parameters: {
      docs: {
        description: {
          component: 'One choice from a few, each shown as a picture.',
        },
      },
    },
  });

  let rabbit = $state.raw(RABBITS[0]);
  let palette = $state.raw(PALETTES[0]);
</script>

<Story name="Large" asChild>
  <Tiles
    label="Rabbits"
    size="large"
    items={RABBITS}
    chosen={rabbit}
    onpick={(item) => (rabbit = item)}
  >
    {#snippet children(item)}<RabbitPicture {...drawingOf(item)} />{/snippet}
  </Tiles>
</Story>

<Story name="Small" asChild>
  <div style="max-width: 26rem">
    <Tiles label="Palettes" items={PALETTES} chosen={palette} onpick={(item) => (palette = item)}>
      {#snippet children(item)}<RabbitPicture {...drawingOf(RABBITS[0], item)} />{/snippet}
    </Tiles>
  </div>
</Story>
