<script lang="ts">
  import IconButton from '$lib/components/primitives/actions/IconButton';
  import TextField from '$lib/components/primitives/forms/TextField';
  import ShapeRow from '$lib/components/site/edit/ShapeRow';
  import ShapeThumb from '$lib/components/site/edit/ShapeThumb';
  import { isAway, type Group, type Shape } from '$lib/editing/edit.js';
  import { cssOf } from '$lib/editing/gradient';
  import type { Editor } from '$lib/workspace/editor.svelte';
  import GroupRow from './GroupRow.svelte';

  type Props = { editor: Editor; group: Group; depth?: number };

  let { editor, group, depth = 0 }: Props = $props();

  const MOST_PARTS = 40;

  let open = $state(false);
  let naming = $state(false);

  const all = $derived(editor.membersOf(group.id));
  const selected = $derived(all.every((shape) => editor.picked.has(shape)));
  const away = $derived(isAway(editor.state, group.id));
  const inner = $derived(editor.state.groups.filter((g) => g.parent === group.id).reverse());
  const parts = $derived(
    all.filter((shape) => shape.group === group.id).sort((a, b) => b.area - a.area),
  );

  const inCss = (shape: Shape) => {
    const paint = editor.paintOf(shape);
    return typeof paint === 'string' ? paint : cssOf(paint);
  };

  function pick(shapes: typeof all, entered: number | null, event: MouseEvent) {
    if (away) return;
    const add = event.shiftKey || event.metaKey || event.ctrlKey;
    editor.select(add ? [...editor.picked, ...shapes] : shapes, { entered });
  }
</script>

<ShapeRow
  {depth}
  faded={away}
  {selected}
  count={naming ? undefined : all.length.toLocaleString('en')}
  onpick={(event) => {
    // A second click on a selected group edits its name.
    if (selected && !event.shiftKey) naming = true;
    else pick(all, group.parent, event);
  }}
  onhover={(over) => editor.offer(over && !away ? all : [])}
>
  {#snippet before()}
    <span class={['fold', open && 'fold--open']}>
      <IconButton
        icon="caret"
        iconSize={16}
        tip="none"
        label="Contents of {group.name}"
        aria-expanded={open}
        onclick={() => (open = !open)}
      />
    </span>
  {/snippet}
  <ShapeThumb shapes={all} paintOf={editor.paintOf} />
  {#if !naming}<b>{group.name}</b>{/if}
  {#snippet after()}
    {#if naming}
      <TextField
        focused
        label="Group name"
        value={group.name}
        onchange={(name) => editor.rename(group, name)}
        onblur={() => (naming = false)}
      />
    {/if}
    <IconButton
      icon={group.hidden ? 'eye-off' : 'eye'}
      tip="none"
      label="{group.hidden ? 'Show' : 'Hide'} {group.name}"
      onclick={() => editor.setHidden(group, !group.hidden)}
    />
  {/snippet}
</ShapeRow>

{#if open}
  {#each inner as child (child.id)}
    <GroupRow {editor} group={child} depth={depth + 1} />
  {/each}
  {#each parts.slice(0, MOST_PARTS) as shape (shape)}
    <ShapeRow
      depth={depth + 2.2}
      faded={away}
      selected={editor.picked.has(shape)}
      count={shape.parts ? `${shape.parts.length.toLocaleString('en')} merged` : undefined}
      onpick={(event) => pick([shape], group.id, event)}
      onhover={(over) => editor.offer(over && !away ? [shape] : [])}
    >
      <i style:background={inCss(shape)}></i>
      {shape.paint.startsWith('#') ? editor.colorOf(shape) : 'Gradient'}
    </ShapeRow>
  {/each}
  {#if parts.length > MOST_PARTS}
    <li class="more">and {(parts.length - MOST_PARTS).toLocaleString('en')} more</li>
  {/if}
{/if}

<style lang="scss">
  @use 'lib/components/primitives/root' as root;

  .fold {
    margin-inline-end: -0.5rem;

    :global(svg) {
      transition: transform var(--token-reference-motion-duration-fast);
    }
  }

  .fold--open :global(svg) {
    transform: rotate(90deg);
  }

  b {
    @include root.truncate;
  }

  i {
    @include root.chip(1.25rem);
  }

  .more {
    padding: var(--token-reference-spacing-2) var(--token-reference-spacing-16);
    color: var(--token-theme-color-text-secondary);
  }
</style>
