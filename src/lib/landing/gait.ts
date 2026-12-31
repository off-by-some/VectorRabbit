import outlines from './gait.json';

// The whole rabbit, running. gait.json holds each part of him as cubic curves in four poses with
// matching points, in half units. Blending two poses gives any moment between them.
const PARTS: number[][][] = outlines;
/** What the parts are, back to front. His far ear is in the same outline as his fur. */
const NAMES = ['fur', 'ear', 'eye', 'nose', 'chest', 'belly'] as const;
export type Part = (typeof NAMES)[number];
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

/** Where each part's points are in a pose. */
const place = {} as Record<Part, [start: number, end: number]>;
let end = 0;
NAMES.forEach((name, i) => (place[name] = [end, (end += PARTS[i][0].length)]));

/** Path data for one part of him. */
export function outlineOf(points: Pose, part: Part) {
  const curve = Array.from(points.subarray(...place[part]), (value) => value.toFixed(1));
  return `M${curve[0]} ${curve[1]}C${curve.slice(2).join(' ')}Z`;
}
/** All but his fur, for where he is drawn in two colors. */
export const trimOf = (points: Pose) =>
  NAMES.slice(1)
    .map((part) => outlineOf(points, part))
    .join('');

const [eye, afterEye] = place.eye;
const middleOfEye = (points: Pose) =>
  [0, 1].map((side) => {
    const values = points.subarray(eye, afterEye).filter((_, i) => i % 2 === side);
    return values.reduce((sum, value) => sum + value, 0) / values.length;
  });
/** How far his head is from where it is when he stands. He holds it level, so it never turns. */
export function headMoved(points: Pose) {
  const [now, standing] = [middleOfEye(points), middleOfEye(STANDING)];
  return { x: now[0] - standing[0], y: now[1] - standing[1] };
}

const eyeHeights = STANDING.subarray(eye, afterEye).filter((_, i) => i % 2);
const lid = (Math.min(...eyeHeights) + Math.max(...eyeHeights)) / 2;
const bend = STANDING.map((_, i) => {
  const height = i % 2 ? 0 : Math.max(0, EARS.root - STANDING[i + 1]);
  return EARS.reach * (height / (EARS.root - EARS.tip)) ** 2;
});

/** A pose with his ears swung forward by `sway`, and his eye shut by `blink`. */
export function fidget(points: Pose, sway: number, blink: number): Pose {
  const next = points.map((value, i) => value + bend[i] * sway);
  for (let i = eye + 1; i < afterEye; i += 2) next[i] += (lid - next[i]) * 0.9 * blink;
  return next;
}
