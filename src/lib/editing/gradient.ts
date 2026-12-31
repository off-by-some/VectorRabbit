// What a gradient is while it is being edited, and the text it is kept as.
// Pure functions: no page, no engine.
import { fromHex, toHex, type Triple } from './palette.js';
import { shadeOf } from './shade';

export type Place = [x: number, y: number];
export type Box = [left: number, top: number, right: number, bottom: number];

export interface Stop {
  /** 0 at the start, 1 at the end. */
  at: number;
  color: string;
  opacity: number;
}

export interface Gradient {
  /** Along a line, or outward from a center. */
  kind: 'straight' | 'round';
  /** Where 0 is: one end of the line, or the center. */
  from: Place;
  /** Where 1 is: the other end, or a point on the rim. */
  to: Place;
  /** How far a round one reaches sideways. As far as `to` for a circle, or an oval. */
  width: number;
  stops: Stop[];
}

const FEWEST = 2;
/** Stops keep their order, and this much room between them. */
const ROOM = 0.01;
const MARGIN = 0.01;

const round = (value: number, digits = 2) => Number(value.toFixed(digits));
const long = (hex: string) => (hex.length === 4 ? hex.replace(/[\da-f]/gi, '$&$&') : hex);
const between = (value: number, low: number, high: number) =>
  Math.min(Math.max(value, low), Math.max(low, high));
export const reachOf = ({ from, to }: Gradient) =>
  Math.sqrt((to[0] - from[0]) ** 2 + (to[1] - from[1]) ** 2);

/* ------------------------------------------------------------------ text */

/** Reads the element the tracer writes, or one from `writeGradient`. */
export function readGradient(row: string): Gradient {
  const read = (name: string, text = row) => new RegExp(` ${name}="([^"]+)"`).exec(text)?.[1];
  const number = (name: string) => Number(read(name) ?? 0);
  const stops = row
    .split('<stop')
    .slice(1)
    .map((stop) => ({
      at: Number(read('offset', stop) ?? 0),
      color: long(read('stop-color', stop) ?? '#000'),
      opacity: Number(read('stop-opacity', stop) ?? 1),
    }));
  if (row.startsWith('<linear')) {
    const from: Place = [number('x1'), number('y1')];
    return { kind: 'straight', from, to: [number('x2'), number('y2')], width: 0, stops };
  }
  const matrix = /matrix\(([^)]+)\)/
    .exec(row)?.[1]
    .split(/[\s,]+/)
    .map(Number);
  // The matrix stretches a circle of one pixel: to the rim, sideways, and into place.
  if (matrix) {
    const [a, b, c, d, x, y] = matrix;
    return { kind: 'round', from: [x, y], to: [x + a, y + b], width: Math.hypot(c, d), stops };
  }
  const [x, y, r] = [number('cx'), number('cy'), number('r')];
  return { kind: 'round', from: [x, y], to: [x + r, y], width: r, stops };
}

/** Without an id, which it gets when a file is written. Equal gradients have equal text. */
export function writeGradient(gradient: Gradient) {
  const { kind, from, to, width, stops } = gradient;
  const [x1, y1, x2, y2] = [...from, ...to].map((value) => round(value));
  const inside = stops
    .map(({ at, color, opacity }) => {
      const offset = at > 0 ? ` offset="${round(at, 4)}"` : '';
      const fade = opacity < 1 ? ` stop-opacity="${round(opacity, 3)}"` : '';
      return `<stop${offset} stop-color="${color}"${fade}/>`;
    })
    .join('');
  const units = 'gradientUnits="userSpaceOnUse"';
  if (kind === 'straight')
    return `<linearGradient x1="${x1}" y1="${y1}" x2="${x2}" y2="${y2}" ${units}>${inside}</linearGradient>`;
  const reach = reachOf(gradient);
  if (Math.abs(reach - width) < 0.01)
    return `<radialGradient cx="${x1}" cy="${y1}" r="${round(reach)}" ${units}>${inside}</radialGradient>`;
  const matrix = matrixOf(gradient).map((value) => round(value));
  return `<radialGradient cx="0" cy="0" r="1" gradientTransform="matrix(${matrix.join(' ')})" ${units}>${inside}</radialGradient>`;
}

/** Turns a circle of one pixel around 0, 0 into a round gradient's rim. */
export function matrixOf(gradient: Gradient): [number, number, number, number, number, number] {
  const { from, to, width } = gradient;
  const reach = reachOf(gradient) || 1;
  const [x, y] = [to[0] - from[0], to[1] - from[1]];
  return [x, y, (-y / reach) * width, (x / reach) * width, ...from];
}

export const inCss = ({ color, opacity }: Stop) =>
  opacity < 1 ? `rgb(${fromHex(color).join(' ')} / ${opacity})` : color;

/** For the page: a preview that fills any box. */
export function cssOf({ kind, from, to, stops }: Gradient) {
  const colors = stops.map((stop) => `${inCss(stop)} ${round(stop.at * 100)}%`).join(', ');
  if (kind === 'round') return `radial-gradient(circle, ${colors})`;
  const angle = (Math.atan2(to[1] - from[1], to[0] - from[0]) * 180) / Math.PI + 90;
  return `linear-gradient(${Math.round(angle)}deg, ${colors})`;
}

/* ----------------------------------------------------------------- places */

/** Where a stop at `at` sits in the picture. */
export const placeOf = ({ from, to }: Gradient, at: number): Place => [
  from[0] + (to[0] - from[0]) * at,
  from[1] + (to[1] - from[1]) * at,
];

/** The other way around: how far along the gradient a place is. Before the start is below 0. */
export function alongOf(gradient: Gradient, [x, y]: Place) {
  const { kind, from, to, width } = gradient;
  const reach = reachOf(gradient) || 1;
  const [dx, dy] = [(to[0] - from[0]) / reach, (to[1] - from[1]) / reach];
  const ahead = ((x - from[0]) * dx + (y - from[1]) * dy) / reach;
  if (kind === 'straight') return ahead;
  return Math.hypot(ahead, ((y - from[1]) * dx - (x - from[0]) * dy) / (width || 1));
}

type Ink = [red: number, green: number, blue: number, opacity: number];
const known = new Map<string, Triple>();
const inkOf = ({ color, opacity }: Stop): Ink => {
  let rgb = known.get(color);
  if (!rgb) known.set(color, (rgb = fromHex(color)));
  return [rgb[0], rgb[1], rgb[2], opacity];
};

/** The color at a part of the way, between the stops on either side. */
export function colorAt({ stops }: Gradient, at: number): Ink {
  let next = 0;
  while (next < stops.length - 1 && stops[next].at < at) next++;
  const b = stops[next];
  if (!next || b.at <= at) return inkOf(b);
  const a = stops[next - 1];
  const [p, q, part] = [inkOf(a), inkOf(b), (at - a.at) / (b.at - a.at)];
  for (let i = 0; i < 4; i++) p[i] += (q[i] - p[i]) * part;
  return p;
}

/** The average over the whole way. */
export function averageOf({ stops }: Gradient): { color: string; opacity: number } {
  const ends = [{ ...stops[0], at: 0 }, ...stops, { ...stops[stops.length - 1], at: 1 }];
  const sums = [0, 0, 0, 0];
  for (let i = 1; i < ends.length; i++) {
    const [a, b] = [ends[i - 1], ends[i]];
    const [p, q] = [inkOf(a), inkOf(b)];
    p.forEach((value, c) => (sums[c] += ((b.at - a.at) * (value + q[c])) / 2));
  }
  const color = toHex(sums.slice(0, 3).map(Math.round) as Triple);
  return { color, opacity: sums[3] };
}

/* ---------------------------------------------------------------- changes */

const middleOf = ([l, t, r, b]: Box): Place => [(l + r) / 2, (t + b) / 2];

/** Down a box, or from its middle to its edges. */
function across(kind: Gradient['kind'], box: Box): Omit<Gradient, 'stops'> {
  const [x, y] = middleOf(box);
  const [, top, right, bottom] = box;
  return kind === 'straight'
    ? { kind, from: [x, top], to: [x, bottom], width: 0 }
    : { kind, from: [x, y], to: [right, y], width: (bottom - top) / 2 };
}

/** A solid color as a gradient: it keeps its color, and fades into a shade of it. */
export const gradientFrom = (color: string, kind: Gradient['kind'], box: Box): Gradient => ({
  ...across(kind, box),
  stops: [
    { at: 0, color, opacity: 1 },
    { at: 1, color: shadeOf(color), opacity: 1 },
  ],
});

/** The same colors, laid out the other way across a box. */
export const turnedInto = (gradient: Gradient, kind: Gradient['kind'], box: Box): Gradient =>
  gradient.kind === kind ? gradient : { ...across(kind, box), stops: gradient.stops };

/** Moved and stretched along with the box it was made for. */
export function refitted(gradient: Gradient, before: Box, after: Box): Gradient {
  const [w, h] = [0, 1].map(
    (i) => (after[i + 2] - after[i]) / Math.max(before[i + 2] - before[i], MARGIN),
  );
  const move = ([x, y]: Place): Place => [
    after[0] + (x - before[0]) * w,
    after[1] + (y - before[1]) * h,
  ];
  const reach = reachOf(gradient) || 1;
  const [dx, dy] = [
    (gradient.to[0] - gradient.from[0]) / reach,
    (gradient.to[1] - gradient.from[1]) / reach,
  ];
  return {
    ...gradient,
    from: move(gradient.from),
    to: move(gradient.to),
    width: gradient.width * Math.hypot(dy * w, dx * h),
  };
}

export const reversed = (gradient: Gradient): Gradient => ({
  ...gradient,
  stops: gradient.stops.map((stop) => ({ ...stop, at: round(1 - stop.at, 4) })).reverse(),
});

export const withColor = (gradient: Gradient, index: number, color: string): Gradient => ({
  ...gradient,
  stops: gradient.stops.map((stop, i) => (i === index ? { ...stop, color } : stop)),
});

/** Slides a stop along, no further than its neighbors. */
export function withStopAt(gradient: Gradient, index: number, at: number): Gradient {
  const { stops } = gradient;
  const low = index ? stops[index - 1].at + ROOM : 0;
  const high = index < stops.length - 1 ? stops[index + 1].at - ROOM : 1;
  const place = round(between(at, low, high), 4);
  return { ...gradient, stops: stops.map((s, i) => (i === index ? { ...s, at: place } : s)) };
}

/** One more stop, in the color that is there already. */
export function withStopAdded(gradient: Gradient, at: number) {
  const place = round(between(at, 0, 1), 4);
  const [r, g, b, opacity] = colorAt(gradient, place);
  const color = toHex([r, g, b].map(Math.round) as Triple);
  const index = gradient.stops.filter((stop) => stop.at <= place).length;
  const stops = gradient.stops.toSpliced(index, 0, { at: place, color, opacity });
  return { gradient: { ...gradient, stops }, index };
}

/** Halfway between the two stops furthest apart, or null once there is no room for another. */
export function roomiest({ stops }: Gradient) {
  let [widest, middle] = [0, 0];
  for (let i = 1; i < stops.length; i++) {
    const [a, b] = [stops[i - 1].at, stops[i].at];
    if (b - a > widest) [widest, middle] = [b - a, (a + b) / 2];
  }
  return widest >= 2 * ROOM ? middle : null;
}

export const canLoseStop = ({ stops }: Gradient) => stops.length > FEWEST;
export const withoutStop = (gradient: Gradient, index: number): Gradient =>
  canLoseStop(gradient) ? { ...gradient, stops: gradient.stops.toSpliced(index, 1) } : gradient;

export type Handle = number | 'center' | 'side';

/** One of the marks on the picture, dragged somewhere else. */
export function withHandleAt(gradient: Gradient, handle: Handle, [x, y]: Place): Gradient {
  const { kind, from, to, width, stops } = gradient;
  const reach = reachOf(gradient) || 1;
  const last = stops.length - 1;
  if (handle === 'side') {
    const away = Math.abs((y - from[1]) * (to[0] - from[0]) - (x - from[0]) * (to[1] - from[1]));
    return { ...gradient, width: Math.max(1, away / reach / (stops[last].at || 1)) };
  }
  if (handle === 'center' || (kind === 'round' && handle === 0 && !stops[0].at)) {
    return { ...gradient, from: [x, y], to: [to[0] + x - from[0], to[1] + y - from[1]] };
  }
  if (kind === 'straight' && (handle === 0 || handle === last)) {
    // The far stop stays where it is, and the line runs through both.
    const other = handle ? 0 : last;
    const still = placeOf(gradient, stops[other].at);
    const gap = stops[handle].at - stops[other].at || 1;
    const step = [(x - still[0]) / gap, (y - still[1]) / gap];
    const start: Place = [
      still[0] - step[0] * stops[other].at,
      still[1] - step[1] * stops[other].at,
    ];
    if (Math.hypot(...step) < 1) return gradient;
    return { ...gradient, from: start, to: [start[0] + step[0], start[1] + step[1]] };
  }
  if (kind === 'round' && handle === last) {
    const at = stops[last].at || 1;
    const next: Place = [from[0] + (x - from[0]) / at, from[1] + (y - from[1]) / at];
    const far = Math.hypot(next[0] - from[0], next[1] - from[1]);
    // An oval keeps its proportions.
    return far < 1 ? gradient : { ...gradient, to: next, width: (width * far) / reach };
  }
  return withStopAt(gradient, handle, alongOf(gradient, [x, y]));
}

/**
 * One gradient carried on as far as another reaches, in the color the other has there.
 * Whether the two really were one is for the caller to check.
 */
export function carriedOn(gradient: Gradient, other: Gradient): Gradient {
  const { stops } = gradient;
  let first = stops[0];
  let last = stops[stops.length - 1];
  for (const stop of other.stops) {
    const at = alongOf(gradient, placeOf(other, stop.at));
    if (at < Math.min(first.at, 0)) first = { ...stop, at };
    if (at > Math.max(last.at, 1)) last = { ...stop, at };
  }
  if (first === stops[0] && last === stops[stops.length - 1]) return gradient;
  const [start, end] = [Math.min(first.at, 0), Math.max(last.at, 1)];
  return {
    ...gradient,
    from: placeOf(gradient, start),
    to: placeOf(gradient, end),
    width: gradient.width * end,
    stops: [first, ...stops.slice(1, -1), last].map((stop) => ({
      ...stop,
      at: (stop.at - start) / (end - start),
    })),
  };
}
