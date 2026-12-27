<script lang="ts">
  import IconButton from '$lib/components/primitives/actions/IconButton';
  import Slider from '$lib/components/primitives/forms/Slider';
  import Card from '$lib/components/primitives/surfaces/Card';
  import type { Editor } from '$lib/workspace/editor.svelte';

  type Props = {
    editor: Editor;
    /** A palette's colors are exact, so there is nothing to loosen. */
    exact: boolean;
  };

  let { editor, exact }: Props = $props();

  const TOOLS = [
    { tool: 'shape', icon: 'cursor-shape', label: 'Select shapes', keys: 'V' },
    { tool: 'color', icon: 'cursor-color', label: 'Select by color', keys: 'W' },
    { tool: 'hand', icon: 'hand', label: 'Move the picture', keys: 'H' },
  ] as const;
</script>

<Card role="toolbar" aria-label="Tools">
  <div class="tools">
    {#each TOOLS as { tool, icon, label, keys }, i (tool)}
      <IconButton
        {icon}
        {label}
        {keys}
        data-tool={tool}
        tip={i ? 'center' : 'start'}
        pressed={editor.tool === tool}
        onclick={() => {
          editor.tool = tool;
          editor.offer([]);
        }}
      />
    {/each}
    <hr />
    <IconButton
      icon="undo"
      label="Undo"
      keys="Mod Z"
      disabled={!editor.canUndo}
      onclick={editor.undo}
    />
    <IconButton
      icon="redo"
      label="Redo"
      keys="Shift Mod Z"
      disabled={!editor.canRedo}
      onclick={editor.redo}
    />
  </div>
</Card>
<!-- Beside the tools and not inside them, so they stay put. -->
{#if editor.tool === 'color' && !exact}
  <div class="match">
    <Card role="group" aria-label="Color match">
      <label>
        <span>Exact</span>
        <Slider
          label="How closely colors must match"
          max={40}
          value={editor.reach}
          valueText={editor.reach ? `Within ${editor.reach}` : 'Exact'}
          oninput={(reach) => editor.setReach(reach)}
        />
        <span>Loose</span>
      </label>
    </Card>
  </div>
{/if}

<style lang="scss">
  @use 'styles/environments' as environments;
  @use 'lib/components/primitives/root' as root;

  .tools {
    display: flex;
    align-items: center;
    gap: 2px;

    // Two fingers, the wheel or the space bar move the picture just as well.
    @include environments.stage(slim) {
      :global([data-tool='hand']) {
        display: none;
      }
    }
  }

  hr {
    inline-size: 1px;
    block-size: 1.375rem;
    margin-inline: 0.375rem;
    background: var(--token-theme-color-border-default);
  }

  .match {
    @include root.enter;

    flex: 0 1 16rem;
    min-inline-size: 3.5rem;
  }

  label {
    display: flex;
    align-items: center;
    gap: var(--token-reference-spacing-3);
    padding-inline: var(--token-reference-spacing-2);
    color: var(--token-theme-color-text-secondary);
  }

  span {
    display: none;

    @include environments.when(wide) {
      display: block;
    }

    @include environments.stage(slim) {
      display: none;
    }
  }
</style>
