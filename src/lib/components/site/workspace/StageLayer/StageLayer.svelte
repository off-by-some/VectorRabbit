<script lang="ts">
  import type { Snippet } from 'svelte';
  import type { Camera } from '$lib/workspace/camera.svelte';

  /**
   * A step's own things, laid over the shared picture. Each has a place that is kept clear
   * in every step (see `feature.stage` in the tokens), so nothing covers the picture and
   * nothing has to move to make room.
   */
  type Props = {
    camera: Camera;
    /** Sits on the picture's top edge, as wide as the picture. */
    caption?: Snippet;
    /** Along the top of the stage. */
    top?: Snippet;
    /** Along the bottom of the stage. */
    bottom?: Snippet;
    /** Anywhere at all. */
    children?: Snippet;
  };

  let { camera, caption, top, bottom, children }: Props = $props();
</script>

<div class="stage-layer">
  {@render children?.()}
  {#if caption}
    <div
      class="stage-layer__caption"
      style:--picture-middle="{(camera.left + camera.right) / 2}px"
      style:--picture-width="{camera.right - camera.left}px"
      style:--picture-top="{camera.top}px"
    >
      {@render caption()}
    </div>
  {/if}
  {#if top}<div class="stage-layer__top">{@render top()}</div>{/if}
  {#if bottom}<div class="stage-layer__bottom">{@render bottom()}</div>{/if}
</div>

<style lang="scss">
  @use 'styles/environments' as environments;

  .stage-layer {
    container: stage / inline-size;
    grid-area: stage;
    position: relative;
    z-index: var(--token-reference-layer-raised);
    overflow: hidden;
    pointer-events: none;

    :global(:is(button, a, input, [role='slider'], [role='toolbar'], [role='group'])) {
      pointer-events: auto;
    }
  }

  .stage-layer__caption {
    position: absolute;
    // Zoomed in, the picture's edge is off the stage; stay in the band at the top.
    inset-block-start: max(var(--token-feature-stage-band), var(--picture-top));
    inset-inline-start: var(--picture-middle);
    // Slim pictures still need room for words.
    inline-size: max(17rem, var(--picture-width));
    max-inline-size: calc(100% - 2 * var(--token-feature-stage-side));
    transform: translate(-50%, -100%);
    display: flex;
    align-items: flex-end;
    justify-content: space-between;
  }

  .stage-layer__top,
  .stage-layer__bottom {
    position: absolute;
    inset-inline: var(--token-feature-stage-edge);
    display: flex;
    align-items: center;
    gap: var(--token-reference-spacing-2);
  }

  .stage-layer__top {
    inset-block-start: 0;
    block-size: var(--token-feature-stage-band);
    justify-content: var(--token-theme-layout-justify);
  }

  // Grows upward when it holds more than fits.
  .stage-layer__bottom {
    inset-block-end: 0;
    padding-inline: var(--token-feature-stage-corner);
    min-block-size: var(--token-feature-stage-band);
    flex-direction: column;
    justify-content: center;

    @include environments.stage(snug) {
      padding-inline: var(--token-feature-stage-corner-snug);
    }

    @include environments.stage(tight) {
      padding-inline: 0;
    }
  }
</style>
