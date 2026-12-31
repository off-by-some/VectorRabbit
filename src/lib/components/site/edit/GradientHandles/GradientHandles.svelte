<script lang="ts">
  import { follow } from '$lib/components/primitives/behavior/follow';
  import { placeOf, reachOf, withHandleAt, type Handle, type Place } from '$lib/editing/gradient';
  import { clamp } from '$lib/utils/format';
  import type { Camera } from '$lib/workspace/camera.svelte';
  import type { Editor } from '$lib/workspace/editor.svelte';

  /** Where a gradient sits in the picture, with a handle for everything that can move. */
  type Props = {
    camera: Camera;
    /** How wide the traced picture is, in its own units. */
    units?: number;
    /** The handles show while what is selected shares a gradient. */
    editor: Editor;
  };

  let { camera, units = camera.picture.width, editor }: Props = $props();

  // Read only where there is one.
  const gradient = $derived(editor.gradient!);

  const STEP = 1;
  /** Handles stay this far inside the stage, so they can always be reached. */
  const EDGE = 14;

  const scale = $derived((camera.picture.width * camera.scale) / units);
  const onStage = ([x, y]: Place): Place => [camera.x + x * scale, camera.y + y * scale];

  const within = (place: Place): Place => {
    const [x, y] = onStage(place);
    const { width, height } = camera.stage;
    return [clamp(x, EDGE, width - EDGE), clamp(y, EDGE, height - EDGE)];
  };

  const last = $derived(gradient.stops[gradient.stops.length - 1].at || 1);
  const reach = $derived(reachOf(gradient));
  const rim = $derived({
    center: onStage(gradient.from),
    reach: reach * last * scale,
    width: gradient.width * last * scale,
    angle:
      (Math.atan2(gradient.to[1] - gradient.from[1], gradient.to[0] - gradient.from[0]) * 180) /
      Math.PI,
  });
  const line = $derived(
    [
      placeOf(gradient, gradient.kind === 'round' ? 0 : gradient.stops[0].at),
      placeOf(gradient, last),
    ].map(onStage),
  );

  const handles = $derived.by(() => {
    const { kind, stops, from, to, width } = gradient;
    const list: { handle: Handle; place: Place; color?: string; label: string }[] = stops.map(
      ({ at, color }, i) => ({
        handle: i,
        place: placeOf(gradient, at),
        color,
        label: `Color ${i + 1}`,
      }),
    );
    if (kind === 'straight') return list;
    const part = (width * last) / (reach || 1);
    const side: Place = [from[0] + (to[1] - from[1]) * part, from[1] - (to[0] - from[0]) * part];
    if (stops[0].at) list.push({ handle: 'center', place: from, label: 'Center' });
    list.push({ handle: 'side', place: side, label: 'Width' });
    return list;
  });

  function grab(event: PointerEvent, handle: Handle, place: Place) {
    if (event.button) return;
    if (typeof handle === 'number') editor.pickStop(handle);
    const start = camera.placeOf(event);
    const before = gradient;
    follow(event, {
      onmove: (now) => {
        const { x: right, y: down } = camera.placeOf(now);
        const [x, y] = [(right - start.x) / scale, (down - start.y) / scale];
        editor.tryGradient(withHandleAt(before, handle, [place[0] + x, place[1] + y]));
      },
      onend: () => editor.settle(),
    });
  }

  function onkeydown(event: KeyboardEvent, handle: Handle, [x, y]: Place) {
    const by = {
      ArrowLeft: [-STEP, 0],
      ArrowRight: [STEP, 0],
      ArrowUp: [0, -STEP],
      ArrowDown: [0, STEP],
    }[event.key];
    if (!by) return;
    event.preventDefault();
    editor.tryGradient(withHandleAt(gradient, handle, [x + by[0] / scale, y + by[1] / scale]));
  }
</script>

{#if editor.gradient}<div class="gradient-handles">
    <svg aria-hidden="true">
      {#each ['under', 'over'] as layer (layer)}
        <g class={layer}>
          {#if gradient.kind === 'round'}
            <ellipse
              rx={rim.reach}
              ry={rim.width}
              transform="translate({rim.center.join(' ')}) rotate({rim.angle})"
            />
          {/if}
          <path d="M{line[0].join(' ')}L{line[1].join(' ')}" />
        </g>
      {/each}
    </svg>
    {#each handles as { handle, place, color, label } (handle)}
      <button
        type="button"
        class={{ held: handle === editor.stop, plain: !color }}
        aria-label="{label}, on the picture"
        style:--x="{within(place)[0]}px"
        style:--y="{within(place)[1]}px"
        style:--color={color}
        onpointerdown={(event) => grab(event, handle, place)}
        onkeydown={(event) => onkeydown(event, handle, place)}
        onkeyup={() => editor.settle()}
      ></button>
    {/each}
  </div>{/if}

<style lang="scss">
  .gradient-handles {
    position: absolute;
    inset: 0;
  }

  svg {
    position: absolute;
    inline-size: 100%;
    block-size: 100%;
    fill: none;
  }

  .under {
    stroke: var(--token-theme-color-marks-handle);
    stroke-width: 4;
  }

  .over {
    stroke: var(--token-theme-color-marks-halo);
    stroke-width: 2;
  }

  ellipse {
    stroke-dasharray: 5 4;
  }

  // Easy to hit, and still small enough to see what is under it.
  button {
    position: absolute;
    inset: var(--y) auto auto var(--x);
    inline-size: 2.25rem;
    block-size: 2.25rem;
    margin: -1.125rem;
    touch-action: none;
    cursor: move;

    &::before {
      content: '';
      position: absolute;
      inset: 0.5rem;
      border: 0.1875rem solid var(--token-theme-color-marks-halo);
      border-radius: var(--token-reference-radius-full);
      background: var(--color);
      box-shadow: 0 0 0 1.5px var(--token-theme-color-marks-handle);
    }
  }

  .plain::before {
    inset: 0.6875rem;
    background: var(--token-theme-color-marks-halo);
  }

  .held {
    z-index: 1;

    &::before {
      inset: 0.375rem;
      border-color: var(--token-theme-color-marks-line);
    }
  }
</style>
