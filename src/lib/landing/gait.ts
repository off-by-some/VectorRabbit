import outlines from './gait.json';

// The whole rabbit, running. gait.json holds its fur and five light patches, each as cubic
// curves in four poses with matching points, in half units. Blending two poses gives any
// moment between them.
const PARTS: number[][][] = outlines;
export const CROUCH = 0;
export const AIR = 1;
export const LAND = 2;
export const STAND = 3;

/** The drawing's size, and the line his feet stand on. */
export const SIZE = { width: 880, height: 680, ground: 630, middle: 476 };

export type Pose = Float32Array<ArrayBuffer>;

// One stride, as [when, pose].
const STRIDE: [number, number][] = [
  [0, CROUCH],
  [0.1, CROUCH],
  [0.27, AIR],
  [0.52, AIR],
  [0.7, LAND],
  [0.8, LAND],
  [1, CROUCH],
];

export const ease = (t: number) => t * t * (3 - 2 * t);

/** A pose, or one `part` of the way to another, lifted off the ground by `lift`. */
export function pose(from: number, to = from, part = 0, lift = 0): Pose {
  const points: number[] = [];
  for (const poses of PARTS) {
    const [a, b] = [poses[from], poses[to]];
    a.forEach((value, i) => points.push((value + (b[i] - value) * part) / 2 + (i % 2 ? lift : 0)));
  }
  return Float32Array.from(points);
}
export const STANDING = pose(STAND);

/** Where his legs are at a moment of the stride, from 0 to 1. */
export function stride(at: number, bounce = 0): Pose {
  const next = STRIDE.findIndex(([when]) => when > at);
  const [start, from] = STRIDE[next - 1];
  const [end, to] = STRIDE[next];
  const part = ease((at - start) / (end - start));
  const up = from === AIR ? (to === AIR ? 1 : 1 - part) : to === AIR ? part : 0;
  const arc = 1 - Math.sin(Math.min(1, Math.max(0, (at - 0.1) / 0.6)) * Math.PI);
  return pose(from, to, part, up * bounce * arc);
}

// What he does once he stands still, as [seconds, amount]: his ears swing on past him and back,
// and then he blinks twice.
const SWAY: [number, number][] = [
  [0, 0],
  [0.19, 1],
  [0.33, -0.46],
  [0.47, 0.17],
  [0.61, 0],
];
const BLINK: [number, number][] = [
  [1.1, 0],
  [1.17, 1],
  [1.25, 0],
  [1.37, 0],
  [1.44, 1],
  [1.52, 0],
];
/** How long that takes. */
export const SETTLED = 1.52;

function follow(keys: [number, number][], time: number) {
  const next = keys.findIndex(([when]) => when > time);
  if (next < 1) return 0;
  const [[start, from], [end, to]] = [keys[next - 1], keys[next]];
  return from + (to - from) * ease((time - start) / (end - start));
}
export const swayAt = (time: number) => follow(SWAY, time);
export const blinkAt = (time: number) => follow(BLINK, time);

/** Where his ears begin. They bend from there, and most of all at the tips. */
const EARS = { root: 190, tip: 23, reach: 69 };
const EYE = 2;

const count = PARTS.map((poses) => poses[0].length);
function outline(points: Pose, from: number, to: number) {
  let d = '';
  let at = 0;
  count.forEach((length, part) => {
    if (part >= from && part < to) {
      const curve = Array.from(points.subarray(at, at + length), (value) => value.toFixed(1));
      d += `M${curve[0]} ${curve[1]}C${curve.slice(2).join(' ')}Z`;
    }
    at += length;
  });
  return d;
}
/** Path data for the two colors he is drawn in. */
export const furOf = (points: Pose) => outline(points, 0, 1);
export const trimOf = (points: Pose) => outline(points, 1, PARTS.length);

const eye = count.slice(0, EYE).reduce((sum, length) => sum + length, 0);
const eyeHeights = STANDING.subarray(eye, eye + count[EYE]).filter((_, i) => i % 2);
const lid = (Math.min(...eyeHeights) + Math.max(...eyeHeights)) / 2;
const bend = STANDING.map((_, i) => {
  const height = i % 2 ? 0 : Math.max(0, EARS.root - STANDING[i + 1]);
  return EARS.reach * (height / (EARS.root - EARS.tip)) ** 2;
});

/** A pose with his ears swung forward by `sway`, and his eye shut by `blink`. */
export function fidget(points: Pose, sway: number, blink: number): Pose {
  const next = points.map((value, i) => value + bend[i] * sway);
  for (let i = eye + 1; i < eye + count[EYE]; i += 2) next[i] += (lid - next[i]) * 0.9 * blink;
  return next;
}
