<script lang="ts">
  import IconButton from '$lib/components/primitives/actions/IconButton';
  import Swatch from '$lib/components/primitives/forms/Swatch';
  import GradientBar from '$lib/components/site/edit/GradientBar';
  import {
    canLoseStop,
    cssOf,
    reversed,
    turnedInto,
    withoutStop,
    type Gradient,
  } from '$lib/editing/gradient';
  import { boxOf, type Editor } from '$lib/workspace/editor.svelte';

  /** For a selection that shares one gradient: its kind, its colors, and which way it runs. */
  type Props = {
    editor: Editor;
    gradient: Gradient;
    /** On two lines, where there is more height than width. */
    stacked?: boolean;
  };

  let { editor, gradient, stacked = false }: Props = $props();

  const KINDS = [
    { kind: 'straight', label: 'Straight gradient' },
    { kind: 'round', label: 'Round gradient' },
  ] as const;

  const turned = (kind: Gradient['kind']) => turnedInto(gradient, kind, boxOf(editor.picked));
</script>

<div class={['gradient-tools', stacked && 'gradient-tools--stacked']}>
  <div class="gradient-tools__kinds">
    <Swatch
      label="Solid color"
      title="Solid color"
      color={editor.color}
      pressed={false}
      onpick={() => editor.flatten()}
    />
    {#each KINDS as { kind, label } (kind)}
      <Swatch
        {label}
        title={label}
        color={editor.color}
        image={cssOf(turned(kind))}
        round={kind === 'round'}
        pressed={gradient.kind === kind}
        onpick={() => editor.setGradient(turned(kind))}
      />
    {/each}
  </div>
  <div class="gradient-tools__bar">
    <GradientBar
      {gradient}
      stop={editor.stop}
      onpick={(index) => editor.pickStop(index)}
      ontry={(next) => editor.tryGradient(next)}
      onset={(next) => editor.setGradient(next)}
      onsettle={() => editor.settle()}
    />
  </div>
  <div class="gradient-tools__actions">
    <IconButton
      icon="swap"
      label="Reverse the colors"
      tip={stacked ? 'none' : 'center'}
      onclick={() => {
        const { stop } = editor;
        editor.setGradient(reversed(gradient));
        editor.pickStop(gradient.stops.length - 1 - stop);
      }}
    />
    <IconButton
      icon="bin"
      label="Remove this color from the gradient"
      tip={stacked ? 'none' : 'end'}
      disabled={!canLoseStop(gradient)}
      onclick={() => {
        const { stop } = editor;
        editor.setGradient(withoutStop(gradient, stop));
        editor.pickStop(Math.max(0, stop - 1));
      }}
    />
  </div>
</div>

<style lang="scss">
  .gradient-tools {
    display: grid;
    grid-template: 'kinds bar actions' / auto minmax(0, 1fr) auto;
    align-items: center;
    column-gap: var(--token-reference-spacing-3);
  }

  .gradient-tools--stacked {
    grid-template:
      'kinds actions' auto
      'bar bar' auto
      / 1fr auto;
    row-gap: var(--token-reference-spacing-1);
  }

  .gradient-tools__kinds {
    --swatch-size: 1.75rem;
    --swatch-width: 1.75rem;

    grid-area: kinds;
    display: flex;
    gap: var(--token-reference-spacing-3);
    padding-inline: var(--token-reference-spacing-2);
  }

  .gradient-tools__bar {
    grid-area: bar;
  }

  .gradient-tools__actions {
    grid-area: actions;
    display: flex;
  }
</style>
