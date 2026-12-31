<script module lang="ts">
  import { defineMeta } from '@storybook/addon-svelte-csf';
  import Burrow from '$lib/components/site/landing/Burrow';
  import content from '$lib/content/en.json';
  import { StoryRabbit } from '$lib/landing/story.svelte';

  const { Story } = defineMeta({
    title: 'Site/Landing/Burrow',
    component: Burrow,
    tags: ['autodocs'],
    parameters: {
      layout: 'fullscreen',
      docs: {
        description: {
          component: 'Five rooms, each with a question. He runs to the one you point at.',
        },
      },
    },
  });

  const story = new StoryRabbit();
</script>

<Story name="Default" asChild>
  <Burrow look={story.look} {...content.burrow} />
</Story>
