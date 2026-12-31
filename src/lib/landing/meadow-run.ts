import { calm } from '$lib/components/primitives/behavior/on-scroll';
import { clamp } from '$lib/utils/format';
import { breeze } from './breeze';
import {
  blinkAt,
  CROUCH,
  fidget,
  outlineOf,
  pose,
  SETTLED,
  SIZE,
  STANDING,
  stride,
  swayAt,
  trimOf,
} from './gait';

interface Stage {
  scene: HTMLElement;
  /** Clips the meadow to where he has been; what is in it moves the other way. */
  shapes: HTMLElement;
  scenery: HTMLElement;
  runner: HTMLElement;
  flip: SVGElement;
  fur: SVGElement;
  trim: SVGElement;
  /** The same thing from the keyboard. */
  slider: HTMLInputElement;
}

/** Where he waits, and how far he can go, in percent of the scene. */
export const RUN = { rest: 56, from: 8, to: 98 };
/** Where his nose is across his own drawing, in percent. */
export const NOSE = 73.9;

/**
 * The rabbit in the meadow. Take hold of him and he keeps up with you; press anywhere else and
 * he runs there. He runs in from the left the first time, turning pixels to shapes behind him.
 */
export function meadowRun({ scene, shapes, scenery, runner, flip, fur, trim, slider }: Stage) {
  const still = calm();
  const wind = breeze(scenery);
  const stop = new AbortController();
  const { signal } = stop;

  let wide = 0;
  let tall = 0;
  let at = RUN.rest;
  let goal = RUN.rest;
  let speed = 0;
  let step = 0;
  let turn = 1;
  let face = 1;
  let arriving = false;
  /** Seconds since he stopped. */
  let rested = Infinity;
  let sway = 0;
  let frame = 0;
  let shown = STANDING.slice();
  const pull = new Float32Array(STANDING.length);
  let grip: { id: number; off: number; held: boolean } | null = null;

  const measure = () => {
    wide = scene.offsetWidth;
    tall = runner.offsetHeight;
  };

  function place() {
    const x = (at / 100) * wide;
    // Only transforms: the browser has nothing to lay out or paint again.
    shapes.style.transform = `translateX(${x - wide}px)`;
    scenery.style.transform = `translateX(${wide - x}px)`;
    runner.style.setProperty('--ran', `${x - (wide * RUN.rest) / 100}px`);
  }
  function wear() {
    const width = Math.abs(face) < 0.08 ? 0.08 * Math.sign(face || 1) : face;
    const now = fidget(shown, sway, blinkAt(rested));
    fur.setAttribute('d', outlineOf(now, 'fur'));
    trim.setAttribute('d', trimOf(now));
    flip.setAttribute('transform', `matrix(${width} 0 0 1 ${SIZE.middle * (1 - width)} 0)`);
  }

  function run() {
    if (frame) return;
    let last = performance.now();
    const next = (time: number) => {
      const passed = clamp((time - last) / 1000, 0.001, 0.05);
      last = time;
      const gap = ((goal - at) / 100) * wide;
      const far = Math.abs(gap);

      // In the hand he follows at once. Sent somewhere, he sprints, and slows as he arrives.
      let go: number;
      if (grip?.held) go = gap * (1 - Math.exp(-passed / 0.028));
      else {
        const pace = arriving
          ? clamp(far * 5, tall, tall * 2.2)
          : clamp(far * 8, tall * 1.4, Math.max(1500, wide * 1.5));
        go = Math.sign(gap) * Math.min(far, passed * pace);
        if (grip && far < 8) grip.held = true;
      }
      const before = at;
      if (far < 0.3) {
        at = goal;
        go = 0;
      } else at += (go / wide) * 100;
      place();

      speed += (go / passed - speed) * (1 - Math.exp(-passed / 0.05));
      // Plants feel him as his chest goes by, a little behind his nose.
      const chest = (percent: number) => (percent / 100) * wide - tall * 0.2 * turn;
      if (at !== before) wind.pass(chest(before), chest(at), speed);
      if (Math.abs(speed) > 50) turn = Math.sign(speed);
      face += (turn - face) * (1 - Math.exp(-passed / 0.045));

      // His legs turn over with the ground covered, but never faster than the eye can follow.
      const running = Math.abs(speed) > 24;
      step = running ? (step + Math.min(Math.abs(go) / (tall * 1.15), passed * 3.4)) % 1 : 0;
      // Setting off again, his ears fall back in line instead of jumping there.
      rested = running ? 0 : rested + passed;
      sway += ((running ? 0 : swayAt(rested)) - sway) * (1 - Math.exp(-passed / 0.02));
      const aim = running ? stride(step, 70) : STANDING;
      const [stiff, damp] = running ? [3000, 105] : [260, 22];

      // Every point is on a small spring, so one pose always flows into the next.
      for (let left = passed; left > 0; left -= 0.006) {
        const slice = Math.min(left, 0.006);
        for (let k = 0; k < aim.length; k++) {
          pull[k] += ((aim[k] - shown[k]) * stiff - pull[k] * damp) * slice;
          shown[k] += pull[k] * slice;
        }
      }
      const restless =
        running ||
        rested < SETTLED ||
        far >= 0.3 ||
        Math.abs(turn - face) > 0.01 ||
        shown.some((value, k) => Math.abs(aim[k] - value) > 0.3 || Math.abs(pull[k]) > 3);
      if (!restless) {
        shown = aim.slice();
        pull.fill(0);
        face = turn;
      }
      wear();
      frame = restless || grip ? requestAnimationFrame(next) : 0;
    };
    frame = requestAnimationFrame(next);
  }

  function send(to: number) {
    goal = clamp(to, RUN.from, RUN.to);
    slider.value = String(goal);
    arriving = false;
    if (still) {
      at = goal;
      place();
    } else run();
  }

  const across = (event: PointerEvent) => event.clientX - scene.getBoundingClientRect().left;
  scene.addEventListener(
    'pointerdown',
    (event) => {
      if (event.button) return;
      const x = across(event);
      const nose = (at / 100) * wide;
      const body = tall * 0.5;
      const held = x > nose - body && x < nose + body * 0.15;
      grip = { id: event.pointerId, off: held ? nose - x : body * 0.45, held };
      scene.setPointerCapture(event.pointerId);
      if (!held) send(((x + grip.off) / wide) * 100);
    },
    { signal },
  );
  scene.addEventListener(
    'pointermove',
    (event) => {
      if (grip?.id === event.pointerId) send(((across(event) + grip.off) / wide) * 100);
    },
    { signal },
  );
  for (const over of ['pointerup', 'pointercancel']) {
    scene.addEventListener(over, () => (grip = null), { signal });
  }
  slider.addEventListener('input', () => send(slider.valueAsNumber), { signal });
  const resized = new ResizeObserver(() => {
    measure();
    place();
  });
  resized.observe(scene);

  measure();
  if (!still) {
    at = ((-tall * 0.35) / wide) * 100;
    shown = pose(CROUCH);
    arriving = true;
    run();
  }
  place();
  // Set by index.html, so he isn't seen before he has run in.
  document.documentElement.classList.remove('expecting');
  return () => {
    stop.abort();
    resized.disconnect();
    wind.stop();
    cancelAnimationFrame(frame);
  };
}
