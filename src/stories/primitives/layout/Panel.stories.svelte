<script module lang="ts">
  import { defineMeta } from '@storybook/addon-svelte-csf';
  import Panel from '$lib/components/primitives/layout/Panel';

  const { Story } = defineMeta({
    title: 'Primitives/Layout/Panel',
    component: Panel,
    tags: ['autodocs'],
    parameters: {
      docs: {
        description: { component: 'The side panel. Its body scrolls; its footer stays put.' },
      },
    },
  });
</script>

<Story name="Default" asChild>
  <div style="max-width: 21.75rem">
    <Panel label="Example">
      <p>What the panel holds</p>
      {#snippet facts()}<span>45 shapes</span>{/snippet}{#snippet action()}<button>
          Always in view
        </button>{/snippet}
    </Panel>
  </div>
</Story>
