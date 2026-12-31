<script module lang="ts">
  import { defineMeta } from '@storybook/addon-svelte-csf';
  import RabbitPicture from '$lib/components/site/landing/RabbitPicture';
  import { StoryRabbit } from '$lib/landing/story.svelte';

  const { Story } = defineMeta({
    title: 'Site/Landing/RabbitPicture',
    component: RabbitPicture,
    tags: ['autodocs'],
    parameters: {
      docs: {
        description: {
          component: 'A rabbit as it was traced, or as its PNG was.',
        },
      },
    },
  });

  const story = new StoryRabbit();
</script>

<Story name="Shapes" asChild>
  <div style="block-size: 24rem"><RabbitPicture {...story.drawing} label="A rabbit" /></div>
</Story>

<Story name="Pixels" asChild>
  <div style="block-size: 24rem">
    <RabbitPicture {...story.drawing} drawn="pixels" label="A rabbit" />
  </div>
</Story>
