<script lang="ts">
  import EditStep from '$lib/EditStep.svelte';
  import ExportStep from '$lib/ExportStep.svelte';
  import TraceStep from '$lib/TraceStep.svelte';
  import Button from '$lib/components/primitives/actions/Button';
  import IconButton from '$lib/components/primitives/actions/IconButton';
  import PictureStage from '$lib/components/site/workspace/PictureStage';
  import ProjectName from '$lib/components/site/workspace/ProjectName';
  import StepNav from '$lib/components/site/workspace/StepNav';
  import WorkspaceShell from '$lib/components/site/workspace/WorkspaceShell';
  import ZoomControls from '$lib/components/site/workspace/ZoomControls';
  import type { Step } from '$lib/projects/types';
  import { roomy } from '$lib/utils/viewport';
  import { session } from '$lib/workspace/session.svelte';
  import { Stage } from '$lib/workspace/stage.svelte';
  import type { Workspace } from '$lib/workspace/workspace.svelte';

  type Props = { workspace: Workspace; step: Step };

  let { workspace, step }: Props = $props();

  // One stage for all three steps. App makes a new page for each project.
  const stage = new Stage();

  const ready = $derived(workspace.ready && !workspace.stale);
  // An address can ask for a step the picture isn't ready for.
  const shown = $derived(ready ? step : 'trace');

  $effect.pre(() => {
    if (shown === 'edit') workspace.edit();
    workspace.visit(shown);
  });
</script>

<svelte:head><title>{workspace.name} - VectorRabbit</title></svelte:head>

<WorkspaceShell>
  {#snippet name()}
    <ProjectName
      name={workspace.name}
      saved={workspace.saved}
      onrename={(name) => workspace.rename(name)}
    />
  {/snippet}
  {#snippet steps()}<StepNav id={workspace.id} step={shown} {ready} />{/snippet}
  {#snippet actions()}
    {#if roomy.current}
      <Button variant="quiet" onclick={session.choose}>New picture</Button>
    {:else}
      <IconButton icon="plus" label="New picture" tip="none" onclick={session.choose} />
    {/if}
  {/snippet}

  <PictureStage picture={workspace.picture} {stage} />
  {#if shown === 'trace'}
    <TraceStep {workspace} {stage} />
  {:else if shown === 'edit'}
    {#if workspace.editor}<EditStep {workspace} {stage} editor={workspace.editor} />{/if}
  {:else}
    <ExportStep {workspace} {stage} />
  {/if}
  <ZoomControls camera={stage.camera} />
</WorkspaceShell>
