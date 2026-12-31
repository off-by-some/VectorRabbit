<script module lang="ts">
  import { defineMeta } from '@storybook/addon-svelte-csf';
  import CompareHandle from '$lib/components/site/workspace/CompareHandle';

  const { Story } = defineMeta({
    title: 'Site/Workspace/CompareHandle',
    component: CompareHandle,
    tags: ['autodocs'],
    parameters: {
      docs: {
        description: {
          component: 'The bar between a picture and its trace. What it is on moves it.',
        },
      },
    },
  });
</script>

<Story name="Default" asChild>
  <div style="position: relative; block-size: 16rem; margin-inline-start: 50%">
    <CompareHandle />
  </div>
</Story>
