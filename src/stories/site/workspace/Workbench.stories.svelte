<script module lang="ts">
  import { defineMeta } from '@storybook/addon-svelte-csf';
  import Workbench from '$lib/components/site/workspace/Workbench';
  import { pngOf } from '$lib/landing/paint';
  import { RABBITS } from '$lib/landing/pictures';
  import { drawingOf } from '$lib/landing/story.svelte';
  import type { Step } from '$lib/projects/types';
  import { Stage } from '$lib/workspace/stage.svelte';
  import { Workspace } from '$lib/workspace/workspace.svelte';

  const { Story } = defineMeta({
    title: 'Site/Workspace/Workbench',
    component: Workbench,
    tags: ['autodocs'],
    parameters: {
      layout: 'fullscreen',
      docs: {
        description: {
          component: 'The whole editor: a page of its own, or one inside another.',
        },
      },
    },
  });

  const [rabbit] = RABBITS;
  const stage = new Stage('frame');
  const opening = pngOf(drawingOf(rabbit)).then((picture) =>
    Workspace.sample('Flower', picture, rabbit.svg),
  );
  let step = $state<Step>('trace');
</script>

<Story name="Default" asChild>
  <div style="position: relative; block-size: 44rem">
    {#await opening then workspace}
      <Workbench {workspace} {stage} {step} onstep={(next) => (step = next)} />
    {/await}
  </div>
</Story>
