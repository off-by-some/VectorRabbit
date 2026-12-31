<script lang="ts">
  import Button from '$lib/components/primitives/actions/Button';
  import IconButton from '$lib/components/primitives/actions/IconButton';
  import Swatch from '$lib/components/primitives/forms/Swatch';
  import BrightnessBar from '$lib/components/site/edit/BrightnessBar';
  import GradientBar from '$lib/components/site/edit/GradientBar';
  import {
    canLoseStop,
    cssOf,
    gradientFrom,
    reversed,
    roomiest,
    turnedInto,
    withoutStop,
    withStopAdded,
    type Gradient,
  } from '$lib/editing/gradient';
  import { boxOf, type Editor } from '$lib/workspace/editor.svelte';

  /**
   * For a selection with one fill. A solid color can be made darker or lighter, or into a
   * gradient; a gradient has its kind, its colors, and which way it runs.
   */
  type Props = {
    editor: Editor;
    /** On two lines, where there is more height than width. */
    stacked?: boolean;
  };

  let { editor, stacked = false }: Props = $props();

  const KINDS = [
    { kind: 'straight', label: 'Straight gradient' },
    { kind: 'round', label: 'Round gradient' },
  ] as const;

  const { gradient } = $derived(editor);
  const room = $derived(gradient && roomiest(gradient));

  const turned = (kind: Gradient['kind']) => {
    const box = boxOf(editor.picked);
    return gradient ? turnedInto(gradient, kind, box) : gradientFrom(editor.color, kind, box);
  };

  /** Changes the gradient, and takes one of its colors in hand. */
  function set(next: Gradient, stop: number) {
    editor.setGradient(next);
    editor.pickStop(stop);
  }
</script>

<div class={['fill-tools', stacked && 'fill-tools--stacked']}>
  <div class="fill-tools__row">
    <div class="fill-tools__kinds">
      <Swatch
        label="Solid color"
        title="Solid color"
        color={editor.color}
        pressed={!gradient}
        onpick={() => gradient && editor.flatten()}
      />
      {#each KINDS as { kind, label } (kind)}
        <Swatch
          {label}
          title={label}
          color={editor.color}
          image={cssOf(turned(kind))}
          round={kind === 'round'}
          pressed={gradient?.kind === kind}
          onpick={() => {
            // A new gradient has its second color in hand, for the next color picked to go to.
            set(turned(kind), gradient ? editor.stop : 1);
          }}
        />
      {/each}
    </div>
    <div class="fill-tools__bar">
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
        <BrightnessBar
          shade={editor.shade}
          ontry={(light) => editor.tryLight(light)}
          onsettle={() => editor.settle()}
        />
      {/if}
    </div>
    {#if gradient}
      <div class="fill-tools__actions">
        <Button
          variant="quiet"
          icon="plus"
          aria-label="Add a color"
          aria-disabled={room === null || undefined}
          onclick={() => {
            if (room === null) return;
            const made = withStopAdded(gradient, room);
            set(made.gradient, made.index);
          }}
        >
          <span class="fill-tools__word">Add color</span>
        </Button>
        <IconButton
          icon="swap"
          label="Reverse the colors"
          tip={stacked ? 'none' : 'center'}
          onclick={() => {
            set(reversed(gradient), gradient.stops.length - 1 - editor.stop);
          }}
        />
        <IconButton
          icon="bin"
          label="Remove this color from the gradient"
          tip={stacked ? 'none' : 'end'}
          disabled={!canLoseStop(gradient)}
          onclick={() => {
            set(withoutStop(gradient, editor.stop), Math.max(0, editor.stop - 1));
          }}
        />
      </div>
    {/if}
  </div>
</div>

<style lang="scss">
  .fill-tools {
    container-type: inline-size;
  }

  .fill-tools__row {
    display: grid;
    grid-template: 'kinds bar actions' / auto minmax(0, 1fr) auto;
    align-items: center;
    column-gap: var(--token-reference-spacing-3);
  }

  .fill-tools__kinds {
    --swatch-size: 1.75rem;
    --swatch-width: 1.75rem;

    grid-area: kinds;
    display: flex;
    gap: var(--token-reference-spacing-3);
    padding-inline: var(--token-reference-spacing-2);
  }

  .fill-tools__bar {
    grid-area: bar;
  }

  .fill-tools__actions {
    grid-area: actions;
    display: flex;
  }

  .fill-tools--stacked .fill-tools__row {
    grid-template:
      'kinds actions' minmax(var(--token-component-control-size), auto)
      'bar bar' auto
      / minmax(0, 1fr) auto;
    gap: var(--token-reference-spacing-1) 0;

    .fill-tools__kinds {
      padding-inline: 0;
    }
  }

  // The plus says it too, where the bar needs the room more.
  @container (inline-size < 32rem) {
    .fill-tools:not(.fill-tools--stacked) .fill-tools__word {
      display: none;
    }
  }

  @container (inline-size < 21rem) {
    .fill-tools__word {
      display: none;
    }
  }
</style>
