<script lang="ts">
  import IconButton from '$lib/components/primitives/actions/IconButton';
  import Card from '$lib/components/primitives/surfaces/Card';
  import { plural } from '$lib/utils/format';
  import type { Editor } from '$lib/workspace/editor.svelte';

  /** What can be done with the selected shapes. */
  type Props = { editor: Editor };

  let { editor }: Props = $props();
</script>

<div class="selection-bar">
  <Card role="toolbar" aria-label="Selected shapes">
    <div class="selection-bar__row">
      <strong>{plural(editor.picked.size, 'shape')}</strong>
      <IconButton
        icon="group"
        label="Group"
        keys="Mod G"
        tip="above"
        disabled={!editor.canGroup}
        onclick={editor.group}
      />
      <IconButton
        icon="ungroup"
        label="Ungroup"
        keys="Shift Mod G"
        tip="above"
        disabled={!editor.canUngroup}
        onclick={editor.ungroup}
      />
      <IconButton icon="bin" label="Remove" keys="Delete" tip="above" onclick={editor.remove} />
    </div>
  </Card>
</div>

<style lang="scss">
  @use 'lib/components/primitives/root' as root;

  .selection-bar {
    @include root.enter;
  }

  .selection-bar__row {
    display: flex;
    align-items: center;
    gap: 2px;
  }

  strong {
    min-inline-size: 6em;
    padding-inline: var(--token-reference-spacing-3) var(--token-reference-spacing-2);
    white-space: nowrap;
  }
</style>
