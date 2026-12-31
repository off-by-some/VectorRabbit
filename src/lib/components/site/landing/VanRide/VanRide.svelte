<script lang="ts">
  import { onMount, type Snippet } from 'svelte';
  import { calm, onScroll } from '$lib/components/primitives/behavior/on-scroll';
  import Band from '$lib/components/primitives/layout/Band';
  import ChapterWords from '$lib/components/site/landing/ChapterWords';
  import type { TwoLines } from '$lib/components/site/landing/ChapterWords/ChapterWords.svelte';
  import Meadow from '$lib/components/site/landing/Meadow';
  import { breeze } from '$lib/landing/breeze';
  import { clamp } from '$lib/utils/format';

  /** The end of the story: the rabbit goes home, on the side of a van. */
  type Props = {
    title: TwoLines;
    text: string;
    /** On the side of the van. */
    picture: Snippet;
    /** Under the words. */
    children: Snippet;
  };

  let { title, text, picture, children }: Props = $props();

  // A steady cruise for the first part, then one long slowdown and a small nod as it stops.
  const DRIVE = 4600;
  const CRUISE = 0.35;
  const NOD = 1200;

  let road: HTMLElement;
  let van: HTMLElement;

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

<Band tone="brand" height="tall">
  <ChapterWords {title} {text}><div class="actions">{@render children()}</div></ChapterWords>
  {#snippet bleed()}
    <div class="road" bind:this={road}>
      <Meadow />
      <div class="van" role="img" aria-label="Your rabbit on the side of a van" bind:this={van}>
        <div class="van__body">
          <svg viewBox="0 0 640 372">
            <use class="van__edge" href="#van-body" />
            <use href="#van-body" />
          </svg>
          <div class="van__side">{@render picture()}</div>
        </div>
        <svg class="van__wheels" viewBox="0 0 640 372">
          {#each [136, 508] as x (x)}
            <g transform="translate({x} 318)"><use class="van__wheel" href="#van-wheel" /></g>
          {/each}
        </svg>
      </div>
    </div>
  {/snippet}
</Band>

<style lang="scss">
  @use 'environments';

  .actions {
    display: grid;
    // As wide as each other: across where both fit, and otherwise one above the other.
    grid-template-columns: repeat(auto-fit, minmax(min(100%, 16.25rem), 1fr));
    gap: var(--token-reference-spacing-3);
    inline-size: min(100%, 34rem);
  }

  .road {
    // How far in, from 0 to 1. Without a script it is simply parked.
    --way: 1;
    --lean: 0deg;

    position: relative;
    flex: none;
    block-size: var(--token-feature-van-scene);
    // At the foot of the band, however tall that is.
    margin-block-start: auto;
  }

  .van {
    position: absolute;
    inset-block-end: 9%;
    inset-inline-start: 50%;
    inline-size: var(--token-feature-van-width);
    margin-inline-start: calc(var(--token-feature-van-width) / -2);
    transform: translateX(calc((var(--way) - 1) * var(--token-feature-van-drive)));
  }

  // Keeps it apart from what is behind, as the rabbit's edge does.
  .van__edge {
    stroke: var(--token-theme-color-surface-brand);
    stroke-width: 9;
    stroke-linejoin: round;
  }

  svg {
    inline-size: 100%;
    overflow: visible;
  }

  .van__wheels {
    position: absolute;
    inset: 0;
  }

  // Between the back doors and the driver.
  .van__side {
    position: absolute;
    inset: 9.5% 38% 31.5% 7%;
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

    .actions {
      // Clear of the van.
      inline-size: calc(var(--token-feature-landing-words) + var(--token-feature-landing-gap) / 2);
    }
  }
</style>
