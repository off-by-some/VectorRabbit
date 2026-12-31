<script lang="ts">
  import { onMount, type Snippet } from 'svelte';
  import { calm, onScroll } from '$lib/components/primitives/behavior/on-scroll';
  import Header from '$lib/components/primitives/typography/Header';
  import Meadow from '$lib/components/site/landing/Meadow';
  import RabbitFace from '$lib/components/site/landing/RabbitFace';
  import { breeze } from '$lib/landing/breeze';
  import type { StoryRabbit } from '$lib/landing/story.svelte';
  import { clamp } from '$lib/utils/format';

  /** The end of the story: the rabbit goes home, on the side of a van. */
  type Props = { rabbit: StoryRabbit; title: string[]; text: string; children?: Snippet };

  let { rabbit, title, text, children }: Props = $props();

  // A steady cruise for the first part, then one long slowdown and a small nod as it stops.
  const DRIVE = 4600;
  const CRUISE = 0.35;
  const NOD = 1200;

  let road: HTMLElement;
  let van: SVGElement;

  onMount(() => {
    if (calm()) return;
    let left: number | null = null;
    let last = 0;
    let frame = 0;
    let front = 0;
    const wind = breeze(road);
    const steer = (way: number, lean = 0) => {
      road.style.setProperty('--way', way.toFixed(4));
      road.style.setProperty('--lean', `${lean.toFixed(2)}deg`);
    };
    const drive = (time: number) => {
      left ??= time;
      const t = (time - left) / DRIVE;
      const after = time - left - DRIVE;
      if (t < 1) {
        const slowing = Math.max(0, t - CRUISE);
        const way = (2 / (1 + CRUISE)) * (t - slowing ** 2 / (2 * (1 - CRUISE)));
        steer(clamp(way, 0, 1), Math.min(1, slowing * 6) * 0.9);
        const now = van.getBoundingClientRect().right;
        if (t && time > last) wind.pass(front, now, ((now - front) / (time - last)) * 1000);
        front = now;
        last = time;
      } else if (after < NOD) {
        const seconds = after / 1000;
        steer(1, 0.9 * Math.exp(-5 * seconds) * Math.cos(13 * seconds));
      } else {
        steer(1);
        return;
      }
      frame = requestAnimationFrame(drive);
    };

    // It sets off when the road comes into view, and waits off screen again once that is gone.
    let away = false;
    steer(0);
    const stop = onScroll(() => {
      const { top, height } = road.getBoundingClientRect();
      if (!away && top + height * 0.45 < innerHeight) {
        away = true;
        frame = requestAnimationFrame(drive);
      } else if (away && top > innerHeight) {
        away = false;
        left = null;
        cancelAnimationFrame(frame);
        steer(0);
      }
    });
    return () => {
      stop();
      cancelAnimationFrame(frame);
      wind.stop();
    };
  });
</script>

<section class="van-ride">
  <div class="van-ride__words">
    <Header role="hero">{title[0]}<br /><span>{title[1]}</span></Header>
    <p>{text}</p>
    <div class="van-ride__actions">{@render children?.()}</div>
  </div>
  <div class="road" bind:this={road}>
    <Meadow />
    <svg
      class="van"
      viewBox="0 0 640 372"
      role="img"
      aria-label="Your rabbit on the side of a van"
      bind:this={van}
    >
      <g class="van__body">
        <use class="van__edge" href="#van-body" />
        <use href="#van-body" />
        <g transform="translate(25 32) scale(0.5968)">
          <RabbitFace look={rabbit.look} pieces={rabbit.pieces} />
        </g>
      </g>
      {#each [136, 508] as x (x)}
        <g transform="translate({x} 318)"><use class="van__wheel" href="#van-wheel" /></g>
      {/each}
    </svg>
  </div>
</section>

<style lang="scss">
  @use 'lib/components/primitives/root' as root;
  @use 'environments';

  .van-ride {
    overflow: hidden;
    background: var(--token-theme-color-surface-brand);
    color: var(--token-theme-color-text-on-brand);
  }

  .van-ride__words {
    @include root.band;

    // The van drives by behind the buttons.
    position: relative;
    z-index: 1;
    display: grid;
    justify-items: var(--token-feature-landing-align);
    gap: var(--token-reference-spacing-5);
    padding-block-start: calc(var(--token-feature-landing-space) * 1.2);
    text-align: var(--token-feature-landing-align);
  }

  span {
    color: var(--token-theme-color-text-on-brand-strong);
  }

  // Clear of the tail of a "y".
  p {
    margin-block-start: var(--token-reference-spacing-2);
    max-inline-size: 25em;
    font-size: var(--token-theme-type-intro);
    font-weight: var(--token-reference-typography-weight-medium);
    text-wrap: pretty;
  }

  .van-ride__actions {
    display: flex;
    flex-wrap: wrap;
    justify-content: center;
    gap: var(--token-reference-spacing-3);
    inline-size: min(100%, 34rem);
    margin-block-start: var(--token-reference-spacing-3);

    // Two across, or both the full width: never one of each.
    > :global(*) {
      flex: 1 1 13.5rem;
    }
  }

  .road {
    // How far in, from 0 to 1. Without a script it is simply parked.
    --way: 1;
    --lean: 0deg;

    position: relative;
    block-size: var(--token-feature-van-scene);
    margin-block-start: var(--token-feature-van-above);
  }

  .van {
    position: absolute;
    inset-block-end: 9%;
    inset-inline-start: 50%;
    inline-size: var(--token-feature-van-width);
    margin-inline-start: calc(var(--token-feature-van-width) / -2);
    overflow: visible;
    transform: translateX(calc((var(--way) - 1) * var(--token-feature-van-drive)));
  }

  // Keeps it apart from what is behind, as the rabbit's edge does.
  .van__edge {
    stroke: var(--token-theme-color-surface-brand);
    stroke-width: 9;
    stroke-linejoin: round;
  }

  .van__body {
    transform: rotate(var(--lean));
    transform-box: fill-box;
    transform-origin: 50% 100%;
  }

  .van__wheel {
    transform: rotate(calc(var(--way) * var(--token-feature-van-turns)));
  }

  @include environments.when(spread) {
    .van {
      // Parked where the page's other edges are.
      inset-inline: auto
        max(var(--token-theme-layout-gutter), calc((100% - var(--token-theme-layout-content)) / 2));
    }

    .van-ride__actions {
      justify-content: start;
    }
  }
</style>
