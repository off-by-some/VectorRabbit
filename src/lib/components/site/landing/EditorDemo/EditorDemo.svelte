<script lang="ts">
  import { onMount, untrack } from 'svelte';
  import Button from '$lib/components/primitives/actions/Button';
  import { calm } from '$lib/components/primitives/behavior/on-scroll';
  import DeviceFrame from '$lib/components/site/landing/DeviceFrame';
  import Workbench from '$lib/components/site/workspace/Workbench';
  import { demoRun, type Hand } from '$lib/landing/demo-run';
  import { pngOf } from '$lib/landing/paint';
  import type { Rabbit } from '$lib/landing/pictures';
  import { drawingOf } from '$lib/landing/story.svelte';
  import type { Step } from '$lib/projects/types';
  import { withoutExtension } from '$lib/utils/format';
  import { wide } from '$lib/utils/viewport';
  import { Stage } from '$lib/workspace/stage.svelte';
  import { Workspace } from '$lib/workspace/workspace.svelte';

  /** The editor itself, playing until someone takes over. Nothing done in it is kept. */
  type Props = {
    /** What it plays with. Another one starts it over. */
    rabbit: Rabbit;
  };

  let { rabbit }: Props = $props();

  let element: HTMLElement;
  let screen = $state<HTMLElement>();
  let seen = $state(false);
  let onScreen = $state(false);
  let playing = $state(true);
  let hand = $state.raw<Hand | null>(null);
  let step = $state<Step>('trace');
  let desk = $state.raw<{ rabbit: Rabbit; workspace: Workspace; stage: Stage } | null>(null);

  onMount(() => {
    playing = !calm();
    // Made ready a little before it is needed, and it plays only where someone can see it.
    const near = new IntersectionObserver(([{ isIntersecting }]) => (seen ||= isIntersecting), {
      rootMargin: '100% 0px',
    });
    const here = new IntersectionObserver(([{ isIntersecting }]) => (onScreen = isIntersecting), {
      threshold: 0.4,
    });
    near.observe(element);
    here.observe(element);
    return () => {
      near.disconnect();
      here.disconnect();
    };
  });

  $effect(() => {
    if (!seen) return;
    const wanted = rabbit;
    let late = false;
    const open = () =>
      pngOf(drawingOf(wanted))
        .then((picture) => Workspace.sample(nameOf(wanted), picture, wanted.svg))
        .then((workspace) => {
          if (late) return;
          step = 'trace';
          desk = { rabbit: wanted, workspace, stage: new Stage('frame') };
        });
    // Once, however fast the changes come.
    const soon = setTimeout(() => void open(), 250);
    return () => {
      late = true;
      clearTimeout(soon);
    };
  });

  $effect(() => {
    if (!desk || !screen || !onScreen || !playing) return;
    const cast = {
      ...desk,
      screen,
      onstep: (next: Step) => (step = next),
      onhand: (next: Hand) => (hand = next),
    };
    // What it looks at while it plays is no reason to start again.
    const stop = untrack(() => demoRun(cast));
    return () => {
      stop();
      hand = null;
    };
  });

  const nameOf = ({ label }: Rabbit) => {
    const name = withoutExtension(label).replace('-', ' ');
    return name[0].toUpperCase() + name.slice(1);
  };
  const takeOver = () => (playing = false);
</script>

<div class="editor-demo" bind:this={element}>
  <!-- Whatever is pressed in here is a control of its own. This only notices. -->
  <div class="editor-demo__device" onpointerdowncapture={takeOver} onkeydowncapture={takeOver}>
    <DeviceFrame device={wide.current ? 'laptop' : 'phone'}>
      <div class="screen" bind:this={screen}>
        {#if desk}
          {#key desk}
            <Workbench
              workspace={desk.workspace}
              stage={desk.stage}
              {step}
              onstep={(next) => (step = next)}
            />
          {/key}
        {/if}
        {#if hand}
          <svg
            class={['hand', hand.pressed && 'hand--pressed']}
            viewBox="0 0 24 24"
            style:translate="{hand.x}px {hand.y}px"
            aria-hidden="true"
          >
            {#if wide.current}<path d="M3 2l15 11.5-7 .8-4 6.2z" />{:else}<circle
                cx="12"
                cy="12"
                r="10"
              />{/if}
          </svg>
        {/if}
      </div>
    </DeviceFrame>
  </div>
  <Button variant="quiet" onclick={() => (playing = !playing)}>
    {playing ? 'Pause the demo, or interact to take control.' : 'Play the demo'}
  </Button>
</div>

<style lang="scss">
  .editor-demo {
    display: grid;
    grid-template-columns: minmax(0, 1fr);
    justify-items: center;
    gap: var(--token-reference-spacing-1);
    inline-size: 100%;
    color: var(--token-theme-color-text-secondary);
  }

  .editor-demo__device {
    display: grid;
    grid-template-columns: minmax(0, 1fr);
    justify-items: center;
    inline-size: 100%;
    color: var(--token-theme-color-text-primary);
  }

  .screen {
    position: absolute;
    inset: 0;
  }

  // Its tip, or the middle of a fingertip, is where it points.
  .hand {
    position: absolute;
    z-index: var(--token-reference-layer-popover);
    inset: 0 auto auto 0;
    inline-size: 2.25rem;
    block-size: 2.25rem;
    margin: -0.1875rem 0 0 -0.25rem;
    fill: var(--token-theme-color-marks-handle);
    stroke: var(--token-theme-color-marks-halo);
    stroke-width: 1.5;
    stroke-linejoin: round;
    pointer-events: none;

    &:has(circle) {
      margin: -1.125rem;
      fill-opacity: 0.45;
    }
  }

  .hand--pressed {
    scale: 0.85;
  }
</style>
