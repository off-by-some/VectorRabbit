<script module lang="ts">
  import { defineMeta } from '@storybook/addon-svelte-csf';
  import GroupCard from '$lib/components/site/landing/GroupCard';
  import RabbitGroups from '$lib/components/site/landing/RabbitGroups';
  import { StoryRabbit } from '$lib/landing/story.svelte';

  const { Story } = defineMeta({
    title: 'Site/Landing/RabbitGroups',
    component: RabbitGroups,
    tags: ['autodocs'],
    parameters: {
      layout: 'fullscreen',
      docs: {
        description: {
          component:
            'Group and Ungroup by the editor’s rules. Pieces of one color become one shape.',
        },
      },
    },
  });

  const rabbit = new StoryRabbit();
</script>

<Story name="Default" asChild>
  <div
    style="display: grid; gap: 2rem; padding: 2rem; background: var(--token-theme-color-surface-highlight)"
  >
    <RabbitGroups {rabbit} />
    <div style="max-inline-size: 27.5rem"><GroupCard {rabbit} /></div>
  </div>
</Story>
