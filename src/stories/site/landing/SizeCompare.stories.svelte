<script module lang="ts">
  import { defineMeta } from '@storybook/addon-svelte-csf';
  import SizeCompare from '$lib/components/site/landing/SizeCompare';
  import content from '$lib/content/en.json';
  import { StoryRabbit } from '$lib/landing/story.svelte';

  const { Story } = defineMeta({
    title: 'Site/Landing/SizeCompare',
    component: SizeCompare,
    tags: ['autodocs'],
    parameters: {
      layout: 'fullscreen',
      docs: {
        description: {
          component:
            'Drag the picture to look around, the bar to compare and the slider to grow it.',
        },
      },
    },
  });

  const rabbit = new StoryRabbit();
</script>

<Story name="Default" asChild>
  <SizeCompare {rabbit} {...content.size} />
</Story>
