<script module lang="ts">
  import { defineMeta } from '@storybook/addon-svelte-csf';
  import Chapter from '$lib/components/site/landing/Chapter';
  import CoatPicker from '$lib/components/site/landing/CoatPicker';
  import RabbitFace from '$lib/components/site/landing/RabbitFace';
  import content from '$lib/content/en.json';
  import { StoryRabbit } from '$lib/landing/story.svelte';

  const { Story } = defineMeta({
    title: 'Site/Landing/Chapter',
    component: Chapter,
    tags: ['autodocs'],
    parameters: {
      layout: 'fullscreen',
      docs: {
        description: {
          component:
            'A picture, what it shows, and something to do with it. Stacked, or side by side.',
        },
      },
    },
  });

  const rabbit = new StoryRabbit();
</script>

<Story name="Default" asChild>
  <Chapter tone="highlight" {...content.colors}>
    {#snippet tool()}<CoatPicker {rabbit} />{/snippet}
    <div style="block-size: 24rem">
      <RabbitFace look={rabbit.look} pieces={rabbit.pieces} />
    </div>
  </Chapter>
</Story>

<Story name="Flipped" asChild>
  <Chapter tone="inverse" flip {...content.groups}>
    <div style="block-size: 24rem">
      <RabbitFace look={rabbit.look} pieces={rabbit.pieces} />
    </div>
  </Chapter>
</Story>
