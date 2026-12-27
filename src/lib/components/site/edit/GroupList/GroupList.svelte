<script lang="ts">
  import PanelSection from '$lib/components/primitives/layout/PanelSection';
  import GroupRow from '$lib/components/site/edit/GroupRow';
  import ShapeRow from '$lib/components/site/edit/ShapeRow';
  import type { Editor } from '$lib/workspace/editor.svelte';

  type Props = { editor: Editor };

  let { editor }: Props = $props();

  const top = $derived(editor.state.groups.filter((group) => group.parent === null).reverse());
  const loose = $derived(editor.state.shapes.filter((shape) => shape.group === null));
</script>

<PanelSection
  title="Groups"
  note={top.length
    ? undefined
    : 'Select a few shapes and group them. Matching colors join into one shape.'}
>
  <ul>
    {#each top as group (group.id)}<GroupRow {editor} {group} />{/each}
    {#if loose.length}
      <ShapeRow
        depth={0.36}
        selected={loose.every((shape) => editor.picked.has(shape))}
        count={loose.length.toLocaleString('en')}
        onpick={() => editor.select(loose)}
        onhover={(over) => editor.offer(over ? loose : [])}
      >
        Not grouped
      </ShapeRow>
    {/if}
  </ul>
</PanelSection>

<style lang="scss">
  // Rows light up past their words, so the words line up with the title.
  ul {
    margin-inline: calc(-1 * var(--token-reference-spacing-3));
  }
</style>
