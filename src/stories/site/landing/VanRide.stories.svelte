<script module lang="ts">
  import { defineMeta } from '@storybook/addon-svelte-csf';
  import Button from '$lib/components/primitives/actions/Button';
  import RabbitPicture from '$lib/components/site/landing/RabbitPicture';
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

  const story = new StoryRabbit();
  const { title, text, save } = content.ending;
</script>

<Story name="Default" asChild>
  <VanRide {title} {text}>
    {#snippet picture()}<RabbitPicture {...story.drawing} />{/snippet}
    <Button size="xl" variant="raised" onclick={story.save}>{save}</Button>
  </VanRide>
</Story>
