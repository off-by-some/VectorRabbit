<script module lang="ts">
  import { defineMeta } from '@storybook/addon-svelte-csf';
  import Card from '$lib/components/primitives/surfaces/Card';

  const { Story } = defineMeta({
    title: 'Primitives/Surfaces/Card',
    component: Card,
    tags: ['autodocs'],
    parameters: {
      docs: { description: { component: 'Anything that floats over the picture.' } },
    },
  });
</script>

<Story name="Default" asChild>
  <div style="max-width: 16rem"><Card padding="md">Floating</Card></div>
</Story>
