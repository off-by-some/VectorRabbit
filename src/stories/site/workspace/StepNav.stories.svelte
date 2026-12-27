<script module lang="ts">
  import { defineMeta } from '@storybook/addon-svelte-csf';
  import StepNav from '$lib/components/site/workspace/StepNav';

  const { Story } = defineMeta({
    title: 'Site/Workspace/StepNav',
    component: StepNav,
    tags: ['autodocs'],
    parameters: {
      docs: {
        description: {
          component: 'The three steps. Editing and exporting wait for the first trace.',
        },
      },
    },
  });
</script>

<Story name="Ready" asChild>
  <div style="max-width: 24rem"><StepNav id="example" step="edit" ready /></div>
</Story>

<Story name="Waiting" asChild>
  <div style="max-width: 24rem"><StepNav id="example" step="trace" ready={false} /></div>
</Story>
