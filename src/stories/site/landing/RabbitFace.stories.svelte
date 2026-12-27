<script module lang="ts">
  import { defineMeta } from '@storybook/addon-svelte-csf';
  import RabbitFace from '$lib/components/site/landing/RabbitFace';
  import { COATS, dress, EVERY_PIECE } from '$lib/landing/rabbit';

  const { Story } = defineMeta({
    title: 'Site/Landing/RabbitFace',
    component: RabbitFace,
    tags: ['autodocs'],
    parameters: {
      docs: {
        description: {
          component: 'The visitor’s rabbit in any coat, as shapes or on a coarse grid.',
        },
      },
    },
  });
</script>

<Story name="Coats" asChild>
  <div style="display: flex; flex-wrap: wrap; gap: 1rem">
    {#each COATS as coat (coat.label)}
      <div style="inline-size: 8rem"><RabbitFace look={dress(coat)} pieces={EVERY_PIECE} /></div>
    {/each}
  </div>
</Story>

<Story name="Pixels" asChild>
  <div style="inline-size: 16rem">
    <RabbitFace look={dress(COATS[0])} pieces={EVERY_PIECE} drawing="pixels" />
  </div>
</Story>
