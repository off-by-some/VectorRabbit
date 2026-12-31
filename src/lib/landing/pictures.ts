// The pictures to start from on the landing page: one rabbit, wearing six different things. Each
// is a real trace, in assets/rabbits. The tracer wrote the outlines; the names were added after.
import { gradientOf, readDoc, type Doc, type Shape } from '$lib/editing/edit.js';
import { writeGradient } from '$lib/editing/gradient';
import bowTieSide from '../../../assets/rabbits/side/bow-tie.svg?raw';
import flowerSide from '../../../assets/rabbits/side/flower.svg?raw';
import monocleSide from '../../../assets/rabbits/side/monocle.svg?raw';
import partyHatSide from '../../../assets/rabbits/side/party-hat.svg?raw';
import shadesSide from '../../../assets/rabbits/side/shades.svg?raw';
import strawHatSide from '../../../assets/rabbits/side/straw-hat.svg?raw';
import bowTie from '../../../assets/rabbits/bow-tie.svg?raw';
import flower from '../../../assets/rabbits/flower.svg?raw';
import monocle from '../../../assets/rabbits/monocle.svg?raw';
import partyHat from '../../../assets/rabbits/party-hat.svg?raw';
import shades from '../../../assets/rabbits/shades.svg?raw';
import strawHat from '../../../assets/rabbits/straw-hat.svg?raw';

/** A color, or two for a gradient from a shape's start to its end. */
export type Paint = string | readonly [from: string, to: string];

/** What a rabbit can wear: a paint for each shape, by name. The rest keep their own. */
export interface Palette {
  label: string;
  paints: Readonly<Record<string, Paint>>;
}

/** A piece of what a rabbit wears, seen from the side. It is painted like the shape it is named after. */
export interface Worn {
  of: string;
  d: string;
}

/** One rabbit to start from. */
export interface Rabbit {
  /** The file it stands for. */
  label: string;
  svg: string;
  /** Drawn over the running rabbit as he stands. */
  worn: readonly Worn[];
}

const wornIn = (drawing: string): Worn[] =>
  Array.from(drawing.matchAll(/ d="([^"]+)" data-name="([^"]+)"/g), ([, d, of]) => ({ of, d }));

export type Several<Item> = readonly [Item, ...Item[]];

export const RABBITS: Several<Rabbit> = [
  { label: 'flower.png', svg: flower, worn: wornIn(flowerSide) },
  { label: 'shades.png', svg: shades, worn: wornIn(shadesSide) },
  { label: 'monocle.png', svg: monocle, worn: wornIn(monocleSide) },
  { label: 'bow-tie.png', svg: bowTie, worn: wornIn(bowTieSide) },
  { label: 'straw-hat.png', svg: strawHat, worn: wornIn(strawHatSide) },
  { label: 'party-hat.png', svg: partyHat, worn: wornIn(partyHatSide) },
];

/** How large every one of them is, in its own units. */
export const SIZE = { width: 1600, height: 1790 };

const FACE = ['Forehead', 'Cheeks', 'Left eye', 'Right eye', 'Smile', 'Mouth'];
/** Shapes each part of the page starts with. */
export const PICKED = { group: FACE, color: ['Forehead'], depth: ['Inner left ear'] } as const;

const dressed = (coat: {
  fur: string;
  ears: Paint;
  forehead: string;
  cheeks: string;
  mouth: string;
  eyes: string;
  smile: string;
}): Palette['paints'] => ({
  Fur: coat.fur,
  'Inner left ear': coat.ears,
  'Inner right ear': coat.ears,
  Forehead: coat.forehead,
  Cheeks: coat.cheeks,
  Mouth: coat.mouth,
  'Left eye': coat.eyes,
  'Right eye': coat.eyes,
  Smile: coat.smile,
});

/** Colors to give any shape. */
export const PAINTS = [
  { name: 'Black', hex: '#20282d' },
  { name: 'Red', hex: '#f0665a' },
  { name: 'Yellow', hex: '#e9af48' },
  { name: 'White', hex: '#ffffff' },
  { name: 'Teal', hex: '#1f7a6b' },
  { name: 'Navy', hex: '#2a2a72' },
];

export const PALETTES: Several<Palette> = [
  { label: 'Its own colors', paints: {} },
  {
    label: 'White and pink',
    paints: dressed({
      fur: '#fff4ea',
      ears: ['#f8bdb8', '#956765'],
      forehead: '#e9af48',
      cheeks: '#f59a92',
      mouth: '#20282d',
      eyes: '#20282d',
      smile: '#20282d',
    }),
  },
  {
    label: 'Red and white',
    paints: dressed({
      fur: '#f0665a',
      ears: ['#ffffff', '#f8bab5'],
      forehead: '#ffffff',
      cheeks: '#20282d',
      mouth: '#ffffff',
      eyes: '#20282d',
      smile: '#ffffff',
    }),
  },
  {
    label: 'Teal and yellow',
    paints: dressed({
      fur: '#1f7a6b',
      ears: ['#ffe49f', '#f8a463'],
      forehead: '#ffd66b',
      cheeks: '#fff4ea',
      mouth: '#ffd66b',
      eyes: '#fff4ea',
      smile: '#1f7a6b',
    }),
  },
  {
    label: 'Navy and pink',
    paints: dressed({
      fur: '#2a2a72',
      ears: ['#ffb6cc', '#f87d8a'],
      forehead: '#9c7be0',
      cheeks: '#fff4ea',
      mouth: '#ff8fb1',
      eyes: '#fff4ea',
      smile: '#2a2a72',
    }),
  },
  {
    label: 'Brown and cream',
    paints: dressed({
      fur: '#7a4a32',
      ears: ['#f9e6d5', '#f3b99f'],
      forehead: '#f6d9be',
      cheeks: '#fff4ea',
      mouth: '#f0927a',
      eyes: '#fff4ea',
      smile: '#7a4a32',
    }),
  },
];
/** What a palette is for. What he holds, and what is behind him, stays as it is. */
export const DRESSED = new Set(PALETTES.flatMap(({ paints }) => Object.keys(paints)));

export interface Reading {
  doc: Doc;
  /** What a shape is called, by its outline. */
  names: Map<string, string>;
  /** The groups it comes with, back to front. */
  groups: { name: string; shapes: Shape[] }[];
}

const read = new WeakMap<Rabbit, Reading>();
/** A rabbit's shapes, and what the file says about them. */
export function readRabbit(rabbit: Rabbit): Reading {
  const known = read.get(rabbit);
  if (known) return known;
  const doc = readDoc(rabbit.svg);
  const names = new Map<string, string>();
  const groups = new Map<string, Shape[]>();
  for (const row of rabbit.svg.split('\n')) {
    const [, d, about] = /^<path fill="[^"]+" d="([^"]+)"(.*)/.exec(row) ?? [];
    if (!d) continue;
    names.set(d, / data-name="([^"]+)"/.exec(about)?.[1] ?? 'Shape');
    const group = / data-id="([^"]+)"/.exec(about)?.[1];
    const shape = doc.first.shapes.find((one) => one.d === d)!;
    if (group) groups.set(group, [...(groups.get(group) ?? []), shape]);
  }
  const reading = { doc, names, groups: [...groups].map(([name, shapes]) => ({ name, shapes })) };
  read.set(rabbit, reading);
  return reading;
}

/** What a shape of a rabbit is filled with in a palette, as the editor writes paints. */
export function paintIn({ doc, names }: Reading, { paints }: Palette, shape: Shape) {
  const first = doc.first.shapes.find(({ d }) => d === shape.d) ?? shape;
  const paint = paints[names.get(first.d) ?? ''];
  if (!paint) return first.paint;
  if (typeof paint === 'string') return paint;
  const gradient = gradientOf(doc, first);
  if (!gradient) return paint[1];
  const stops = gradient.stops.map((stop) => ({ ...stop, color: paint[Math.round(stop.at)] }));
  return writeGradient({ ...gradient, stops });
}
