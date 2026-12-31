<script module lang="ts">
  import { defineMeta } from '@storybook/addon-svelte-csf';
  import RabbitStage from '$lib/components/site/landing/RabbitStage';
  import { StoryRabbit } from '$lib/landing/story.svelte';

  const { Story } = defineMeta({
    title: 'Site/Landing/RabbitStage',
    component: RabbitStage,
    tags: ['autodocs'],
    parameters: {
      docs: {
        description: {
          component:
            'A rabbit whose shapes can be picked. Tap one, or press Tab to go through them.',
        },
      },
    },
  });

  const story = new StoryRabbit();
  const { editors, nameOf } = story;
</script>

<Story name="One at a time" asChild>
  <div style="block-size: 28rem">
    <RabbitStage editor={editors.color} {nameOf} tap="replace" />
  </div>
</Story>

<Story name="Several" asChild>
  <div style="block-size: 28rem">
    <RabbitStage editor={editors.group} {nameOf} tap="add" />
  </div>
</Story>
