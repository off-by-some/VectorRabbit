<script module lang="ts">
  import { defineMeta } from '@storybook/addon-svelte-csf';
  import Button from '$lib/components/primitives/actions/Button';
  import ToolCard from '$lib/components/primitives/surfaces/ToolCard';

  const { Story } = defineMeta({
    title: 'Primitives/Surfaces/ToolCard',
    component: ToolCard,
    tags: ['autodocs'],
    parameters: {
      docs: {
        description: {
          component: 'Tools for one thing, named by a title that is read aloud when it changes.',
        },
      },
    },
  });
</script>

<Story name="Default" asChild>
  <div style="max-width: 30rem">
    <ToolCard title="6 shapes">
      {#snippet actions()}<Button variant="soft" icon="group">Group</Button>{/snippet}
      <p>The tools go here.</p>
    </ToolCard>
  </div>
</Story>
