<script module lang="ts">
  import { defineMeta } from '@storybook/addon-svelte-csf';
  import Icon from '$lib/components/primitives/media/Icon';
  import { ICONS, type IconName } from '$lib/components/primitives/media/Icon/icons';

  const names = Object.keys(ICONS) as IconName[];

  const { Story } = defineMeta({
    title: 'Primitives/Media/Icon',
    component: Icon,
    tags: ['autodocs'],
    parameters: {
      docs: {
        description: {
          component: 'One path each. Line icons take a weight; step symbols are solid.',
        },
      },
    },
  });
</script>

<Story name="All" asChild>
  <div style="display: flex; flex-wrap: wrap; gap: 1rem">
    {#each names as name (name)}<Icon {name} size={24} />{/each}
  </div>
</Story>
