<script lang="ts">
  import { untrack, type Snippet } from 'svelte';
  import RabbitPicture from '$lib/components/site/landing/RabbitPicture';
  import { withGroups, type Shape } from '$lib/editing/edit.js';
  import { SIZE } from '$lib/landing/pictures';
  import { Camera } from '$lib/workspace/camera.svelte';
  import type { Editor } from '$lib/workspace/editor.svelte';

  /** A rabbit whose shapes can be picked. */
  type Props = {
    editor: Editor;
    /** What each shape is called, for the buttons over them. */
    nameOf: (shape: Shape) => string;
    /** Whether a tap adds a shape to what is picked, with its group, or takes its place. */
    tap: 'add' | 'replace';
    /** Laid over the picture. The camera says where that is. */
    children?: Snippet<[Camera]>;
  };

  let { editor, nameOf, tap, children }: Props = $props();

  const NO_ROOM = { top: 0, right: 0, bottom: 0, left: 0 };
  const camera = new Camera();
  let element: HTMLElement;
  let width = $state(0);
  let height = $state(0);

  $effect.pre(() => {
    const stage = { width, height };
    if (width && height) untrack(() => camera.resize(stage, SIZE, NO_ROOM));
  });
  $effect(() => {
    camera.element = element;
  });

  const { shapes } = $derived(editor.visible);
  /** With the color that is being tried on, before it is settled on. */
  const paintOf = $derived.by(() => {
    const { trial, gradient, picked } = editor;
    return (shape: Shape) =>
      trial && picked.has(shape) ? (gradient ?? trial) : editor.paintOf(shape);
  });
  const outline = (some: Iterable<Shape>) => [...some].map(({ d }) => d).join('');

  function pick(shape: Shape) {
    if (tap === 'replace') {
      editor.select([shape]);
      return;
    }
    const unit = withGroups(editor.state, [shape]);
    const rest = editor.list.filter((one) => !unit.includes(one));
    editor.select(editor.picked.has(shape) ? rest : [...rest, ...unit]);
  }
</script>

<div class="rabbit-stage" bind:this={element} bind:clientWidth={width} bind:clientHeight={height}>
  <RabbitPicture {shapes} {paintOf} />
  {#if width}
    <svg>
      <g transform="translate({camera.x} {camera.y}) scale({camera.scale})">
        <!-- From the bottom up, as they are drawn. -->
        {#each shapes as shape (shape)}
          <path
            class="shape"
            d={shape.d}
            role="button"
            tabindex="0"
            aria-label={nameOf(shape)}
            aria-pressed={editor.picked.has(shape)}
            onclick={() => pick(shape)}
            onkeydown={(event) => {
              if (event.key !== 'Enter' && event.key !== ' ') return;
              event.preventDefault();
              pick(shape);
            }}
          />
        {/each}
        {#if editor.offered.length}
          <path class="halo" d={outline(editor.offered)} />
          <path class="line" d={outline(editor.offered)} />
        {/if}
        {#if editor.picked.size}
          <path class="halo halo--picked" d={outline(editor.picked)} />
          <path class="line line--picked" d={outline(editor.picked)} />
        {/if}
      </g>
    </svg>
    <div class="over">{@render children?.(camera)}</div>
  {/if}
</div>

<style lang="scss">
  .rabbit-stage {
    position: relative;
    inline-size: 100%;
    block-size: 100%;
    -webkit-tap-highlight-color: transparent;
  }

  svg,
  .over {
    position: absolute;
    inset: 0;
    inline-size: 100%;
    block-size: 100%;
  }

  svg {
    overflow: visible;
  }

  .shape {
    fill: transparent;
    cursor: pointer;

    // An outline would follow its box.
    &:focus-visible {
      outline: none;
      stroke: var(--ring);
      stroke-width: 6px;
      stroke-dasharray: 8 6;
      vector-effect: non-scaling-stroke;
    }
  }

  .halo,
  .line {
    fill: none;
    pointer-events: none;
    vector-effect: non-scaling-stroke;
  }

  .halo {
    stroke: var(--token-theme-color-marks-halo);
    stroke-width: 3.5px;
  }

  .line {
    stroke: var(--token-theme-color-marks-line);
    stroke-width: 1.5px;
  }

  .halo--picked {
    stroke-width: 5px;
  }

  .line--picked {
    stroke-width: 2.5px;
  }

  // Only what is meant to be held gets in the way of the shapes.
  .over {
    pointer-events: none;

    :global(*) {
      pointer-events: none;
    }

    :global(button) {
      pointer-events: auto;
    }
  }
</style>
