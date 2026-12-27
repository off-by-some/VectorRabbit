<script module lang="ts">
  import { defineMeta } from '@storybook/addon-svelte-csf';
  import NewProjectCard from '$lib/components/site/projects/NewProjectCard';

  const { Story } = defineMeta({
    title: 'Site/Projects/NewProjectCard',
    component: NewProjectCard,
    tags: ['autodocs'],
    parameters: {
      docs: { description: { component: 'The blank notebook at the front of the shelf.' } },
    },
  });
</script>

<Story name="Default" asChild>
  <div style="max-width: 16rem"><NewProjectCard onclick={() => {}} /></div>
</Story>
