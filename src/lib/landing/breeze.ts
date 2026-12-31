import { clamp } from '$lib/utils/format';

// Where the plants of assets/art/meadow.svg stand, and how far each gives: flowers a lot, trees
// hardly. The drawing leans them by --bend-x, and lifts the bird by --hop.
const GIVE: Record<number, number> = {
  120: 0.9,
  216: 0.22,
  312: 0.5,
  424: 0.3,
  504: 1.1,
  568: 0.8,
  616: 0.95,
  656: 1.1,
  984: 1.1,
  1032: 0.8,
  1096: 0.8,
  1384: 0.2,
  1464: 0.55,
  1544: 0.4,
  1608: 1.1,
};
const BIRD = 424;
const TILE = 1648;
const HEIGHT = 400;

const MOST = 13; // degrees
const STIFF = 95;
const DAMP = 5.5;
const GRAVITY = 420;

/**
 * What the wind of something passing does to a meadow: plants lean along with it and swing back,
 * and the bird hops. `pass` says that it went from one place to another, in pixels from the left
 * of `meadow`, this many pixels a second.
 */
export function breeze(meadow: HTMLElement) {
  const plants = Object.entries(GIVE).map(([x, give]) => ({ x: +x, give, lean: 0, speed: 0 }));
  let hop = 0;
  let rise = 0;
  let frame = 0;
  let last = 0;

  function settle(time: number) {
    let left = clamp((time - last) / 1000, 0.001, 0.05);
    last = time;
    for (; left > 0; left -= 0.008) {
      const slice = Math.min(left, 0.008);
      for (const plant of plants) {
        plant.speed -= (plant.lean * STIFF + plant.speed * DAMP) * slice;
        plant.lean = clamp(plant.lean + plant.speed * slice, -MOST, MOST);
      }
      rise -= GRAVITY * slice;
      hop = Math.max(0, hop + rise * slice);
    }
    let restless = hop > 0;
    for (const plant of plants) {
      if (Math.abs(plant.lean) + Math.abs(plant.speed) / 10 < 0.05) plant.lean = plant.speed = 0;
      else restless = true;
      meadow.style.setProperty(`--bend-${plant.x}`, `${plant.lean.toFixed(2)}deg`);
    }
    meadow.style.setProperty('--hop', `${(-hop).toFixed(1)}px`);
    frame = restless ? requestAnimationFrame(settle) : 0;
  }

  return {
    pass(from: number, to: number, speed: number) {
      const unit = meadow.offsetHeight / HEIGHT;
      const start = meadow.offsetWidth / 2 - (TILE / 2) * unit;
      const [low, high] = [Math.min(from, to), Math.max(from, to)];
      // The drawing repeats to both sides.
      const reached = (x: number) =>
        [-1, 0, 1].some((tile) => {
          const at = start + (x + tile * TILE) * unit;
          return at > low && at <= high;
        });
      const push = clamp(speed / unit / 7, -150, 150);
      for (const plant of plants) if (reached(plant.x)) plant.speed += push * plant.give;
      if (hop === 0 && reached(BIRD)) rise = clamp(Math.abs(push) * 1.4, 60, 130);
      if (!frame) {
        last = performance.now();
        frame = requestAnimationFrame(settle);
      }
    },
    stop: () => cancelAnimationFrame(frame),
  };
}
