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
            'A rabbit whose shapes are selected as they are in the editor. Press Tab to go through them.',
        },
      },
    },
  });

  const story = new StoryRabbit();
  const { editors, nameOf } = story;
</script>

<Story name="Default" asChild>
  <div style="block-size: 28rem">
    <RabbitStage editor={editors.color} {nameOf} />
  </div>
</Story>

<Story name="Something to undo" asChild>
  <div style="block-size: 28rem">
    <RabbitStage editor={editors.group} {nameOf} onundo={story.undo} />
  </div>
</Story>
