<script lang="ts">
  import Button from '$lib/components/primitives/actions/Button';
  import Panel from '$lib/components/primitives/layout/Panel';
  import Dialog from '$lib/components/primitives/surfaces/Dialog';
  import ColorPanel from '$lib/components/site/trace/ColorPanel';
  import DetailPanel from '$lib/components/site/trace/DetailPanel';
  import EditedNotice from '$lib/components/site/trace/EditedNotice';
  import KindPanel from '$lib/components/site/trace/KindPanel';
  import QualityPanel from '$lib/components/site/trace/QualityPanel';
  import TraceProgress from '$lib/components/site/trace/TraceProgress';
  import CompareBar from '$lib/components/site/workspace/CompareBar';
  import CompareTags from '$lib/components/site/workspace/CompareTags';
  import StageLayer from '$lib/components/site/workspace/StageLayer';
  import StageNote from '$lib/components/site/workspace/StageNote';
  import type { Step } from '$lib/projects/types';
  import { plural } from '$lib/utils/format';
  import type { Stage } from '$lib/workspace/stage.svelte';
  import type { Workspace } from '$lib/workspace/workspace.svelte';

  type Props = { workspace: Workspace; stage: Stage; onstep: (step: Step) => void };

  let { workspace, stage, onstep }: Props = $props();

  let sampling = $state(false);
  let asking = $state(false);

  const { picture } = $derived(workspace);
  const edited = $derived(!!workspace.editor?.changed);
  const settled = $derived(!workspace.progress && !workspace.stale);
  const comparing = $derived(settled && !!workspace.vector && !sampling);

  $effect.pre(() => {
    stage.behave({
      vector: comparing ? workspace.vector : null,
      comparing,
      sampling,
      onsample: (hex) => {
        sampling = false;
        workspace.setColor({ hex });
      },
    });
  });

  function onkeydown(event: KeyboardEvent) {
    if (!stage.hears(event)) return;
    if (event.key === 'Escape') sampling = false;
    if (edited || !(event.metaKey || event.ctrlKey) || event.key.toLowerCase() !== 'z') return;
    event.preventDefault();
    if (event.shiftKey) workspace.redoSetting();
    else workspace.undoSetting();
  }
</script>

<svelte:window {onkeydown} />

<StageLayer camera={stage.camera}>
  {#if comparing}<CompareBar {stage} />{/if}
  {#snippet caption()}
    {#if comparing}<CompareTags />{/if}
  {/snippet}
  {#snippet bottom()}
    {#if !settled}
      <TraceProgress
        progress={workspace.progress}
        problem={workspace.problem}
        onstop={() => workspace.stop()}
        onstart={() => workspace.trace()}
      />
    {:else if sampling}
      <StageNote>Pick a color from the picture</StageNote>
    {:else}
      <StageNote>Drag the bar to compare</StageNote>
    {/if}
  {/snippet}
</StageLayer>

<Panel label="Trace settings" onlyWide>
  {#if edited}
    <EditedNotice ondiscard={() => (asking = true)} />
  {:else}
    <ColorPanel {workspace} sampler={{ active: sampling, toggle: () => (sampling = !sampling) }} />
    <DetailPanel {workspace} />
    <KindPanel {workspace} />
    <QualityPanel {workspace} />
  {/if}
  {#snippet facts()}
    <span>
      {settled && workspace.vector ? plural(workspace.vector.shapes, 'shape') : 'Tracing…'}
    </span>
    <span>{picture.width.toLocaleString('en')} × {picture.height.toLocaleString('en')}</span>
  {/snippet}
  {#snippet action()}
    <Button
      size="lg"
      icon="step-edit"
      onclick={() => onstep('edit')}
      disabled={!settled || !workspace.vector}
    >
      Edit the shapes
    </Button>
  {/snippet}
</Panel>

<Dialog
  open={asking}
  title="Undo all your edits?"
  message="The picture goes back to how it was first traced."
  yes="Undo my edits"
  no="Keep them"
  onanswer={(yes) => {
    asking = false;
    if (yes) workspace.discardEdits();
  }}
/>
