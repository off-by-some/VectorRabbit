<script module lang="ts">
  // Stays as it was left, in every project.
  const tray = $state({ low: false });
</script>

<script lang="ts">
  import IconButton from '$lib/components/primitives/actions/IconButton';
  import Button from '$lib/components/primitives/actions/Button';
  import Panel from '$lib/components/primitives/layout/Panel';
  import PanelSection from '$lib/components/primitives/layout/PanelSection';
  import { swipe } from '$lib/components/primitives/behavior/swipe';
  import Toast from '$lib/components/primitives/status/Toast';
  import Card from '$lib/components/primitives/surfaces/Card';
  import EditTools from '$lib/components/site/edit/EditTools';
  import FillTools from '$lib/components/site/edit/FillTools';
  import GradientBar from '$lib/components/site/edit/GradientBar';
  import GradientHandles from '$lib/components/site/edit/GradientHandles';
  import GroupList from '$lib/components/site/edit/GroupList';
  import InkPanel from '$lib/components/site/edit/InkPanel';
  import InkSwatches from '$lib/components/site/edit/InkSwatches';
  import SelectionBar from '$lib/components/site/edit/SelectionBar';
  import StageLayer from '$lib/components/site/workspace/StageLayer';
  import StageNote from '$lib/components/site/workspace/StageNote';
  import type { Shape } from '$lib/editing/edit.js';
  import { fillWith } from '$lib/picture/vector';
  import type { Step } from '$lib/projects/types';
  import { plural } from '$lib/utils/format';
  import { isTouch } from '$lib/utils/platform';
  import { token } from '$lib/utils/tokens';
  import { snug, wide } from '$lib/utils/viewport';
  import { pathOf, type Editor } from '$lib/workspace/editor.svelte';
  import type { Stage } from '$lib/workspace/stage.svelte';
  import type { Workspace } from '$lib/workspace/workspace.svelte';

  type Props = { workspace: Workspace; stage: Stage; editor: Editor; onstep: (step: Step) => void };

  let { workspace, stage, editor, onstep }: Props = $props();

  let sampling = $state(false);
  let spaceHeld = $state(false);

  const vector = $derived(workspace.vector!);
  const before = $derived(workspace.traced!.shapes);
  const hasPicked = $derived(editor.picked.size > 0);
  const { gradient } = $derived(editor);
  /** Beside the tools if both fit; if not, with the other controls. */
  const floating = $derived(stage.camera.stage.width >= snug());
  const low = $derived(tray.low && !wide.current);
  const click = isTouch ? 'Tap' : 'Click';
  const hint = $derived(
    sampling
      ? 'Pick a color from the picture'
      : editor.tool === 'hand'
        ? 'Drag to move the picture'
        : editor.tool === 'color'
          ? editor.offered.length
            ? `${plural(editor.offered.length, 'shape')} in this color`
            : `${click} a color to select every shape that has it`
          : isTouch
            ? 'Tap shapes to select them'
            : 'Click a shape, or drag a box around several',
  );

  // Says what just happened, for as long as it takes to read.
  $effect(() => {
    if (!editor.note) return;
    const timer = setTimeout(() => (editor.note = ''), 2000 + editor.note.length * 35);
    return () => {
      clearTimeout(timer);
    };
  });

  const joined = (shapes: Iterable<Shape>) => {
    const path = new Path2D();
    for (const shape of shapes) path.addPath(pathOf(shape));
    return path;
  };
  const pickedPath = $derived(joined(editor.picked));
  const offeredPath = $derived(joined(editor.offered));

  /** What is selected, what a click would select, and a color being tried on. */
  function overlay(pen: CanvasRenderingContext2D, px: number) {
    const line = token('--token-theme-color-marks-line');
    const halo = token('--token-theme-color-marks-halo');
    const fill = token('--token-theme-color-marks-fill');
    const outline = (path: Path2D, ...lines: [width: number, color: string][]) => {
      for (const [width, color] of lines) {
        pen.lineWidth = width * px;
        pen.strokeStyle = color;
        pen.stroke(path);
      }
    };
    if (hasPicked) {
      const { trial } = editor;
      if (gradient) {
        // Its colors are being judged, so nothing is laid over them.
        if (trial) {
          if (gradient.stops.some((stop) => stop.opacity < 1)) {
            pen.globalCompositeOperation = 'destination-out';
            fillWith(pen, pickedPath, halo);
            pen.globalCompositeOperation = 'source-over';
          }
          fillWith(pen, pickedPath, gradient);
        }
      } else fillWith(pen, pickedPath, trial ?? fill);
      if (trial && !gradient) outline(pickedPath, [1.5, trial]);
      else outline(pickedPath, [5, halo], [2.5, line]);
    }
    // What is selected already needs no hint, and its colors stay as they are.
    if (editor.offered.some((shape) => !editor.picked.has(shape))) {
      pen.fillStyle = fill;
      pen.fill(offeredPath);
      outline(offeredPath, [3.5, halo], [1.5, line]);
    }
  }

  $effect.pre(() => {
    stage.behave({
      vector,
      selecting: editor.tool !== 'hand' && !spaceHeld,
      sampling,
      overlay,
      onpick: (point, how, again) => {
        // Fingers have no Escape key: a tap beside everything lets go of it.
        if (isTouch && !editor.shapeAt(point.x, point.y)) editor.selectNone();
        else editor.pick(point.x, point.y, how, again);
      },
      onbox: (a, b, how) => {
        editor.pickBox(
          [Math.min(a.x, b.x), Math.min(a.y, b.y), Math.max(a.x, b.x), Math.max(a.y, b.y)],
          how,
        );
      },
      onhover: (point) => {
        if (point) editor.hover(point.x, point.y);
        else editor.offer([]);
      },
      onsample: (hex) => {
        sampling = false;
        editor.useColor(hex);
      },
    });
  });

  function onkeydown(event: KeyboardEvent) {
    if (!stage.hears(event)) return;
    const target = event.target as Element;
    if (target.closest('input:not([type=range])')) return;
    const key = event.key.toLowerCase();
    let run: (() => void) | undefined;

    if ((event.metaKey || event.ctrlKey) && !event.altKey) {
      run = event.shiftKey
        ? { z: editor.redo, g: editor.ungroup, a: editor.selectNone, i: editor.invert }[key]
        : { z: editor.undo, y: editor.redo, g: editor.group, a: editor.selectAll }[key];
    } else if (!event.altKey && !event.metaKey && !event.ctrlKey) {
      run = {
        v: () => (editor.tool = 'shape'),
        w: () => (editor.tool = 'color'),
        h: () => (editor.tool = 'hand'),
        i: () => (sampling = hasPicked && !sampling),
        delete: editor.remove,
        backspace: editor.remove,
        escape: sampling ? () => (sampling = false) : editor.selectNone,
      }[key];
      const ink = /^[1-9]$/.test(key) && editor.inks[Number(key) - 1];
      if (ink) run = () => editor.use(ink);
      if (key === ' ' && !target.closest('button, a, input')) run = () => (spaceHeld = true);
    }
    if (!run) return;
    event.preventDefault();
    if (!event.repeat || key === 'z' || key === 'y') run();
  }
</script>

<svelte:window
  {onkeydown}
  onkeyup={(event) => event.key === ' ' && (spaceHeld = false)}
  onblur={() => (spaceHeld = false)}
/>

{#snippet fold(icon: 'raise' | 'down', label: string)}
  {#if !wide.current}
    <IconButton
      {icon}
      {label}
      variant="soft"
      tip="none"
      aria-expanded={!low}
      onclick={() => (tray.low = !low)}
    />
  {/if}
{/snippet}

<StageLayer camera={stage.camera}>
  {#if !sampling && editor.tool !== 'hand'}
    <GradientHandles camera={stage.camera} units={vector.width} {editor} />
  {/if}
  {#snippet top()}
    <EditTools {editor} exact={vector.limited} />
    {#if editor.even && floating}
      <div class="floating">
        <Card role="toolbar" aria-label="Fill"><FillTools {editor} /></Card>
      </div>
    {/if}
  {/snippet}
  {#snippet bottom()}
    {#if editor.note}<div class="said"><Toast>{editor.note}</Toast></div>{/if}
    {#if hasPicked && !sampling}<SelectionBar {editor} />{:else}<StageNote>{hint}</StageNote>{/if}
  {/snippet}
</StageLayer>

{#snippet line()}
  <div class="line" {@attach swipe((way) => (tray.low = way === 'down'))}>
    {#if gradient}
      <GradientBar
        {gradient}
        stop={editor.stop}
        onpick={(index) => editor.pickStop(index)}
        ontry={(next) => editor.tryGradient(next)}
        onset={(next) => editor.setGradient(next)}
        onsettle={() => editor.settle()}
      />
    {:else}
      <InkSwatches {editor} line />
    {/if}
    {@render fold('raise', 'Show colors and groups')}
  </div>
{/snippet}

<Panel label="Shapes" onlyWide line={low ? line : null}>
  {#if editor.even && !floating}
    <div class="docked"><FillTools {editor} stacked /></div>
  {/if}
  <InkPanel
    {editor}
    sampler={{ active: sampling, toggle: () => (sampling = !sampling) }}
    grip={wide.current ? undefined : swipe((way) => (tray.low = way === 'down'))}
  >
    {#snippet control()}{@render fold('down', 'Hide colors and groups')}{/snippet}
  </InkPanel>
  <PanelSection
    title="Groups"
    note={editor.state.groups.length
      ? undefined
      : 'Select a few shapes and group them. Matching colors join into one shape.'}
  >
    <GroupList {editor} />
  </PanelSection>
  {#snippet facts()}
    <span>{plural(vector.shapes, 'shape')}</span>
    {#if vector.shapes !== before}<span>{before.toLocaleString('en')} before</span>{/if}
  {/snippet}
  {#snippet action()}
    <Button size="lg" icon="step-export" onclick={() => onstep('export')}>Export</Button>
  {/snippet}
</Panel>

<style lang="scss">
  @use 'lib/components/primitives/root' as root;

  .floating {
    @include root.enter;

    flex: 0 1 38rem;
    min-inline-size: 0;
  }

  .docked {
    padding: var(--token-reference-spacing-3) var(--token-reference-spacing-6)
      var(--token-reference-spacing-2);
    border-block-end: 1px solid var(--token-theme-color-border-default);
  }

  .line {
    display: grid;
    grid-template-columns: minmax(0, 1fr) auto;
    align-items: center;
    gap: var(--token-reference-spacing-4);
    touch-action: pan-x;
  }

  // Just above whatever is in the band, without pushing it.
  .said {
    position: absolute;
    inset-block-end: 100%;
    display: grid;
    justify-items: center;
  }
</style>
