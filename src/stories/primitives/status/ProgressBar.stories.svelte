<script module lang="ts">
  import { defineMeta } from '@storybook/addon-svelte-csf';
  import ProgressBar from '$lib/components/primitives/status/ProgressBar';

  const { Story } = defineMeta({
    title: 'Primitives/Status/ProgressBar',
    component: ProgressBar,
    tags: ['autodocs'],
    parameters: {
      docs: { description: { component: 'How far along something is, from 0 to 1.' } },
    },
  });
</script>

<Story name="Default" asChild>
  <div style="max-width: 20rem"><ProgressBar label="Tracing" value={0.62} /></div>
</Story>
