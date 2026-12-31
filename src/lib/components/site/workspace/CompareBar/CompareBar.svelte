<script lang="ts">
  import CompareHandle from '$lib/components/site/workspace/CompareHandle';
  import { clamp } from '$lib/utils/format';
  import type { Stage } from '$lib/workspace/stage.svelte';

  /** The bar between the original and the trace. */
  type Props = { stage: Stage };

  let { stage }: Props = $props();

  const { camera } = $derived(stage);
  const width = $derived(camera.picture.width * camera.scale);
  const at = $derived(clamp(camera.x + stage.split * width, camera.left, camera.right));
  const part = $derived(Math.round(((at - camera.left) / (camera.right - camera.left)) * 100));

  let grabbed: number | null = null;

  const move = (x: number) => {
    stage.split = (clamp(x, camera.left, camera.right) - camera.x) / width;
  };

  function onkeydown(event: KeyboardEvent) {
    const step = (event.shiftKey ? 0.1 : 0.02) * width;
    const to = {
      ArrowLeft: at - step,
      ArrowDown: at - step,
      ArrowRight: at + step,
      ArrowUp: at + step,
      Home: camera.left,
      End: camera.right,
    }[event.key];
    if (to === undefined) return;
    event.preventDefault();
    event.stopPropagation();
    move(to);
  }
</script>

<div
  class="compare-bar"
  role="slider"
  tabindex="0"
  aria-label="Compare the original with the traced picture"
  aria-valuemin="0"
  aria-valuemax="100"
  aria-valuenow={part}
  aria-valuetext="{part}% original"
  style:transform="translateX({at}px)"
  style:top="{camera.top}px"
  style:height="{camera.bottom - camera.top}px"
  {onkeydown}
  onpointerdown={(event) => {
    if (event.button) return;
    event.stopPropagation();
    event.currentTarget.setPointerCapture(event.pointerId);
    grabbed = camera.placeOf(event).x - at;
  }}
  onpointermove={(event) => {
    if (grabbed !== null) move(camera.placeOf(event).x - grabbed);
  }}
  onpointerup={() => (grabbed = null)}
  onpointercancel={() => (grabbed = null)}
>
  <CompareHandle />
</div>

<style lang="scss">
  .compare-bar {
    position: absolute;
    inset-inline-start: -1.5rem;
    inline-size: 3rem;
    display: grid;
    place-items: center;
    cursor: ew-resize;
    touch-action: none;
    outline: none;
  }
</style>
