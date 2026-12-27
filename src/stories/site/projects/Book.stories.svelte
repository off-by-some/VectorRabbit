<script module lang="ts">
  import { defineMeta } from '@storybook/addon-svelte-csf';
  import Book from '$lib/components/site/projects/Book';

  const { Story } = defineMeta({
    title: 'Site/Projects/Book',
    component: Book,
    tags: ['autodocs'],
    parameters: {
      docs: {
        description: {
          component:
            'A notebook cover. Saved projects and the blank one for a new picture are both made from it.',
        },
      },
    },
  });
</script>

<Story name="Cover" asChild>
  <div style="max-width: 16rem"><Book name="Toucan" color="#7ed3c4" href="#/" /></div>
</Story>

<Story name="Dark cover" asChild>
  <div style="max-width: 16rem"><Book name="Rocket" color="#2a2a72" dark href="#/" /></div>
</Story>

<Story name="Blank" asChild>
  <div style="max-width: 16rem"><Book name="New picture" onclick={() => {}} /></div>
</Story>
