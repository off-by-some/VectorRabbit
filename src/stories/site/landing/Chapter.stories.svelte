<script module lang="ts">
  import { defineMeta } from '@storybook/addon-svelte-csf';
  import Chapter from '$lib/components/site/landing/Chapter';
  import RabbitPicture from '$lib/components/site/landing/RabbitPicture';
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
          component: 'Words beside a picture, and something to do with it under them.',
        },
      },
    },
  });

  const story = new StoryRabbit();
</script>

<Story name="Default" asChild>
  <Chapter tone="highlight" height="tall" {...content.colors}>
    {#snippet picture()}<RabbitPicture {...story.drawing} />{/snippet}
    <p>The tools go here.</p>
  </Chapter>
</Story>

<Story name="Picture first" asChild>
  <Chapter tone="inverse" height="tall" pictureSide="left" {...content.groups}>
    {#snippet picture()}<RabbitPicture {...story.drawing} />{/snippet}
  </Chapter>
</Story>
