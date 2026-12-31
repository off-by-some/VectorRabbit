<script lang="ts">
  import type { Snippet } from 'svelte';
  import EditStep from '$lib/EditStep.svelte';
  import ExportStep from '$lib/ExportStep.svelte';
  import TraceStep from '$lib/TraceStep.svelte';
  import PictureStage from '$lib/components/site/workspace/PictureStage';
  import ProjectName from '$lib/components/site/workspace/ProjectName';
  import StepNav from '$lib/components/site/workspace/StepNav';
  import WorkspaceShell from '$lib/components/site/workspace/WorkspaceShell';
  import ZoomControls from '$lib/components/site/workspace/ZoomControls';
  import type { Step } from '$lib/projects/types';
  import { Stage } from '$lib/workspace/stage.svelte';
  import type { Workspace } from '$lib/workspace/workspace.svelte';

  /** The whole editor, on a page of its own or in a frame on another. Made anew for each workspace. */
  type Props = {
    workspace: Workspace;
    step: Step;
    /** Someone asked for another step. Nothing moves until `step` does. */
    onstep: (step: Step) => void;
    /** One for all three steps. Left out, the editor has the page to itself. */
    stage?: Stage;
    /** Where the logo leads. */
    home?: string;
    /** At the end of the top bar. */
    actions?: Snippet;
  };

  let { workspace, step, onstep, stage = new Stage(), home, actions }: Props = $props();

  const ready = $derived(workspace.ready && !workspace.stale);
  // An address can ask for a step the picture isn't ready for.
  const shown = $derived(ready ? step : 'trace');

  $effect.pre(() => {
    if (shown === 'edit') workspace.edit();
    workspace.visit(shown);
  });
</script>

<WorkspaceShell {home} {actions}>
  {#snippet name()}
    <ProjectName
      name={workspace.name}
      saved={workspace.saved}
      onrename={(name) => workspace.rename(name)}
    />
  {/snippet}
  {#snippet steps()}<StepNav step={shown} {ready} {onstep} />{/snippet}

  <PictureStage picture={workspace.picture} {stage} />
  {#if shown === 'trace'}
    <TraceStep {workspace} {stage} {onstep} />
  {:else if shown === 'edit'}
    {#if workspace.editor}<EditStep {workspace} {stage} editor={workspace.editor} {onstep} />{/if}
  {:else}
    <ExportStep {workspace} {stage} />
  {/if}
  <ZoomControls camera={stage.camera} />
</WorkspaceShell>
