<script module lang="ts">
  import { defineMeta } from '@storybook/addon-svelte-csf';
  import VanRide from '$lib/components/site/landing/VanRide';
  import content from '$lib/content/en.json';
  import { StoryRabbit } from '$lib/landing/story.svelte';

  const { Story } = defineMeta({
    title: 'Site/Landing/VanRide',
    component: VanRide,
    tags: ['autodocs'],
    parameters: {
      layout: 'fullscreen',
      docs: {
        description: {
          component: 'The rabbit drives in on the side of a van when the road comes into view.',
        },
      },
    },
  });

  const rabbit = new StoryRabbit();
</script>

<Story name="Default" asChild>
  <VanRide {rabbit} title={content.ending.title} text={content.ending.text} />
</Story>
