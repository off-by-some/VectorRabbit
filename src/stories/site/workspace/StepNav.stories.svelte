<script module lang="ts">
  import { defineMeta } from '@storybook/addon-svelte-csf';
  import type { Step } from '$lib/projects/types';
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

  let step = $state<Step>('edit');
</script>

<Story name="Ready" asChild>
  <div style="max-width: 24rem">
    <StepNav {step} ready onstep={(next) => (step = next)} />
  </div>
</Story>

<Story name="Waiting" asChild>
  <div style="max-width: 24rem"><StepNav step="trace" ready={false} onstep={() => {}} /></div>
</Story>
