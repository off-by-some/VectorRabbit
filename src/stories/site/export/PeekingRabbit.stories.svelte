<script module lang="ts">
  import { defineMeta } from '@storybook/addon-svelte-csf';
  import PeekingRabbit from '$lib/components/site/export/PeekingRabbit';

  const { Story } = defineMeta({
    title: 'Site/Export/PeekingRabbit',
    component: PeekingRabbit,
    tags: ['autodocs'],
    parameters: {
      docs: { description: { component: 'Looks over the top edge of the finished picture.' } },
    },
  });
</script>

<Story name="Default" asChild>
  <div style="display: flex; justify-content: flex-end; max-width: 20rem; padding-top: 2rem">
    <PeekingRabbit />
  </div>
</Story>
