<script module lang="ts">
  import { defineMeta } from '@storybook/addon-svelte-csf';
  import Band from '$lib/components/primitives/layout/Band';

  const { Story } = defineMeta({
    title: 'Primitives/Layout/Band',
    component: Band,
    tags: ['autodocs'],
    parameters: {
      layout: 'fullscreen',
      docs: {
        description: {
          component:
            'A stretch of page, edge to edge. What is in it lines up with every other band.',
        },
      },
    },
  });
</script>

<Story name="Page" asChild>
  <Band tone="page"><p>Everything in here starts at the same edge.</p></Band>
</Story>

<Story name="Raised" asChild>
  <Band tone="raised"><p>Everything in here starts at the same edge.</p></Band>
</Story>

<Story name="Stage" asChild>
  <Band tone="stage"><p>Everything in here starts at the same edge.</p></Band>
</Story>

<Story name="Brand" asChild>
  <Band tone="brand"><p>Everything in here starts at the same edge.</p></Band>
</Story>

<Story name="Highlight" asChild>
  <Band tone="highlight"><p>Everything in here starts at the same edge.</p></Band>
</Story>

<Story name="Inverse" asChild>
  <Band tone="inverse"><p>Everything in here starts at the same edge.</p></Band>
</Story>

<Story name="Soil" asChild>
  <Band tone="soil"><p>Everything in here starts at the same edge.</p></Band>
</Story>
