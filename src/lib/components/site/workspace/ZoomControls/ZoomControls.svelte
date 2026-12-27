<script lang="ts">
  import IconButton from '$lib/components/primitives/actions/IconButton';
  import Card from '$lib/components/primitives/surfaces/Card';
  import type { Camera } from '$lib/workspace/camera.svelte';

  type Props = { camera: Camera };

  let { camera }: Props = $props();
</script>

<div class="zoom-controls">
  <Card role="group" aria-label="Zoom">
    <IconButton
      icon="minus"
      label="Zoom out"
      tip="none"
      disabled={camera.fits}
      onclick={() => camera.zoomBy(1 / 1.5)}
    />
    <button type="button" aria-label="Show at full size" onclick={() => camera.glideTo(1)}>
      {Math.round(camera.scale * 100)}%
    </button>
    <IconButton icon="plus" label="Zoom in" tip="none" onclick={() => camera.zoomBy(1.5)} />
    <IconButton
      icon="fit"
      label="Fit to view"
      tip="none"
      disabled={camera.fits}
      onclick={camera.fit}
    />
  </Card>
</div>

<style lang="scss">
  @use 'styles/environments' as environments;

  // Holds one corner of the stage in every step. `feature.stage.corner` keeps others out.
  .zoom-controls {
    container: stage / inline-size;
    grid-area: stage;
    z-index: var(--token-reference-layer-raised);
    align-self: end;
    display: none;
    align-items: center;
    justify-content: flex-end;
    block-size: var(--token-feature-stage-band);
    padding-inline: var(--token-feature-stage-edge);
    // As wide as the stage, to measure it. Only the card itself is there to touch.
    pointer-events: none;

    :global(.card) {
      display: flex;
      align-items: center;
      pointer-events: auto;

      @include environments.stage(tight) {
        display: none;
      }
    }

    @include environments.when(wide) {
      display: flex;
    }

    // Fingers pinch, and need the room more than the buttons.
    @include environments.when(touch) {
      display: none;
    }
  }

  button {
    inline-size: 3.5rem;
    min-block-size: var(--token-component-control-size);
    font-size: var(--token-theme-type-detail);
    font-weight: var(--token-reference-typography-weight-bold);

    @include environments.stage(snug) {
      display: none;
    }
  }
</style>
