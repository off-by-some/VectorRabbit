<script module lang="ts">
  import { defineMeta } from '@storybook/addon-svelte-csf';
  import RunningRabbit from '$lib/components/site/landing/RunningRabbit';
  import { AIR, CROUCH, LAND, pose, STAND } from '$lib/landing/gait';
  import { RABBITS } from '$lib/landing/pictures';
  import { StoryRabbit } from '$lib/landing/story.svelte';

  const { Story } = defineMeta({
    title: 'Site/Landing/RunningRabbit',
    component: RunningRabbit,
    tags: ['autodocs'],
    parameters: {
      docs: {
        description: {
          component: 'The rabbit from the side, painted like the one in the picture.',
        },
      },
    },
  });

  const looks = RABBITS.map((rabbit) => {
    const story = new StoryRabbit();
    story.start(rabbit);
    return story.look;
  });
  const poses = [STAND, CROUCH, AIR, LAND].map((one) => pose(one));
</script>

<Story name="Default" asChild>
  <div
    style="display: grid; grid-template-columns: repeat(4, 1fr); background: var(--token-theme-color-art-gold)"
  >
    {#each looks as look, i (i)}
      {#each poses as one, j (j)}
        <svg viewBox="0 -20 880 700"><RunningRabbit {look} pose={one} /></svg>
      {/each}
    {/each}
  </div>
</Story>
