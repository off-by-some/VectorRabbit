<script module lang="ts">
  import { defineMeta } from '@storybook/addon-svelte-csf';
  import CompareTags from '$lib/components/site/workspace/CompareTags';

  const { Story } = defineMeta({
    title: 'Site/Workspace/CompareTags',
    component: CompareTags,
    tags: ['autodocs'],
    parameters: {
      docs: { description: { component: 'Names the two sides of the compare bar.' } },
    },
  });
</script>

<Story name="Default" asChild>
  <div style="display: flex; justify-content: space-between; max-width: 24rem"><CompareTags /></div>
</Story>
