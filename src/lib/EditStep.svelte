<script lang="ts">
  import Button from '$lib/components/primitives/actions/Button';
  import Panel from '$lib/components/primitives/layout/Panel';
  import Toast from '$lib/components/primitives/status/Toast';
  import EditTools from '$lib/components/site/edit/EditTools';
  import GroupList from '$lib/components/site/edit/GroupList';
  import InkPanel from '$lib/components/site/edit/InkPanel';
  import SelectionBar from '$lib/components/site/edit/SelectionBar';
  import StageLayer from '$lib/components/site/workspace/StageLayer';
  import StageNote from '$lib/components/site/workspace/StageNote';
  import type { Shape } from '$lib/editing/edit.js';
  import { links } from '$lib/router.svelte';
  import { plural } from '$lib/utils/format';
  import { isTouch } from '$lib/utils/platform';
  import { token } from '$lib/utils/tokens';
  import { pathOf, type Editor } from '$lib/workspace/editor.svelte';
  import type { Stage } from '$lib/workspace/stage.svelte';
  import type { Workspace } from '$lib/workspace/workspace.svelte';

  type Props = { workspace: Workspace; stage: Stage; editor: Editor };

  let { workspace, stage, editor }: Props = $props();

  let sampling = $state(false);
  let spaceHeld = $state(false);

  const vector = $derived(workspace.vector!);
  const before = $derived(workspace.traced!.shapes);
  const hasPicked = $derived(editor.picked.size > 0);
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
      pen.fillStyle = editor.tint ?? fill;
      pen.fill(pickedPath);
      if (editor.tint) outline(pickedPath, [1.5, editor.tint]);
      else outline(pickedPath, [5, halo], [2.5, line]);
    }
    if (editor.offered.length) {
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
        editor.pick(point.x, point.y, how, again);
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
        editor.keepColor(hex);
        editor.paint(hex);
      },
    });
  });

  function onkeydown(event: KeyboardEvent) {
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
      const ink = /^[1-9]$/.test(key) && hasPicked && workspace.inks[Number(key) - 1];
      if (ink) {
        run = () => {
          editor.paint(ink);
        };
      }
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

<StageLayer camera={stage.camera}>
  {#snippet top()}<EditTools {editor} exact={vector.limited} />{/snippet}
  {#snippet bottom()}
    {#if editor.note}<div class="said"><Toast>{editor.note}</Toast></div>{/if}
    {#if hasPicked && !sampling}<SelectionBar {editor} />{:else}<StageNote>{hint}</StageNote>{/if}
  {/snippet}
</StageLayer>

<Panel label="Shapes" onlyWide>
  <InkPanel
    {editor}
    {sampling}
    inks={workspace.inks}
    onsample={() => (sampling = !sampling)}
    onpick={(hex) => {
      editor.paint(hex);
    }}
  />
  <GroupList {editor} />
  {#snippet facts()}
    <span>{plural(vector.shapes, 'shape')}</span>
    {#if vector.shapes !== before}<span>{before.toLocaleString('en')} before</span>{/if}
  {/snippet}
  {#snippet action()}
    <Button size="lg" icon="step-export" href={links.work(workspace.id, 'export')}>Export</Button>
  {/snippet}
</Panel>

<style lang="scss">
  // Just above whatever is in the band, without pushing it.
  .said {
    position: absolute;
    inset-block-end: 100%;
    display: grid;
    justify-items: center;
  }
</style>
