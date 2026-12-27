// Grouping, for the rabbit on the landing page. It follows the editor's rules (lib/editing):
// whole groups nest, a single one takes in loose pieces, and one color in a group is one shape.
import { PIECES, type Look, type Piece, type Slot } from './rabbit';

export interface Folder {
  name: string;
  kids: Unit[];
}
/** A piece on its own, or a group of them. */
export type Unit = Piece | Folder;
export interface Grouping {
  units: Unit[];
  chosen: Piece[];
}

/** One shape in a piece. The smile is a line on the muzzle, so it isn't counted. */
interface Shape {
  slot: Slot;
  /** How many shapes it stands for: the eyes are two. */
  count: number;
}
const SHAPES: Record<Piece, Shape[]> = {
  'ear-left': [
    { slot: 'fur', count: 1 },
    { slot: 'trim', count: 1 },
  ],
  'ear-right': [
    { slot: 'fur', count: 1 },
    { slot: 'trim', count: 1 },
  ],
  head: [
    { slot: 'fur', count: 1 },
    { slot: 'eye', count: 2 },
  ],
  blaze: [{ slot: 'blaze', count: 1 }],
  muzzle: [{ slot: 'muzzle', count: 1 }],
  mouth: [{ slot: 'mouth', count: 1 }],
};

export const isFolder = (unit: Unit): unit is Folder => typeof unit !== 'string';
export const inside = (unit: Unit): Piece[] =>
  isFolder(unit) ? unit.kids.flatMap(inside) : [unit];

/** Without the pieces that were removed, or the groups that leaves empty. */
export const present = (units: Unit[], gone: Piece[]): Unit[] =>
  units.flatMap((unit): Unit[] => {
    if (!isFolder(unit)) return gone.includes(unit) ? [] : [unit];
    const kids = present(unit.kids, gone);
    return kids.length ? [{ ...unit, kids }] : [];
  });

/** The shapes directly in a group, by color: how many went in to make each one. */
export function merged(folder: Folder, look: Look) {
  const heaps = new Map<string, number>();
  for (const piece of folder.kids) {
    if (isFolder(piece)) continue;
    for (const { slot, count } of SHAPES[piece]) {
      const color = look[piece][slot]!;
      heaps.set(color, (heaps.get(color) ?? 0) + count);
    }
  }
  return [...heaps].map(([color, count]) => ({ color, count }));
}

export function countShapes(unit: Unit, look: Look): number {
  if (!isFolder(unit)) return SHAPES[unit].reduce((sum, { count }) => sum + count, 0);
  const deeper = unit.kids.filter(isFolder);
  return merged(unit, look).length + deeper.reduce((sum, kid) => sum + countShapes(kid, look), 0);
}

const touched = ({ units, chosen }: Grouping) =>
  units.filter((unit) => inside(unit).some((piece) => chosen.includes(piece)));
export const canJoin = (state: Grouping) => {
  const mine = touched(state);
  return mine.length > 1 || mine.some((unit) => !isFolder(unit));
};
export const canPart = (state: Grouping) => touched(state).some(isFolder);

const nameFor = (pieces: Piece[]) =>
  ({
    'ear-left ear-right': 'Ears',
    'blaze head mouth muzzle': 'Face',
    'blaze ear-left ear-right head mouth muzzle': 'Rabbit',
  })[[...pieces].sort().join(' ')];

export function join(state: Grouping): Grouping & { made?: string } {
  if (!canJoin(state)) return state;
  const mine = touched(state);
  const folders = mine.filter(isFolder);
  const only = folders.length === 1 ? folders[0] : undefined;
  const taken = JSON.stringify(state.units);
  let n = 1;
  while (taken.includes(`"Group ${n}"`)) n++;
  const made: Folder = {
    name: nameFor(mine.flatMap(inside)) ?? only?.name ?? `Group ${n}`,
    kids: only ? [...only.kids, ...mine.filter((unit) => unit !== only)] : mine,
  };
  const units = [...state.units.filter((unit) => !mine.includes(unit)), made];
  return { units, chosen: nextUp(units), made: made.name };
}

/** What is left over is picked next, so the same button finishes the rabbit. */
export function nextUp(units: Unit[]) {
  const loose = units.filter((unit) => !isFolder(unit));
  return (loose.length ? loose : units).flatMap(inside);
}

/** One level: groups inside come out whole. */
export function part(state: Grouping): Grouping {
  const mine = touched(state).filter(isFolder);
  if (!mine.length) return state;
  const out = mine.flatMap((folder) => folder.kids);
  const kept = state.units.filter((unit) => !mine.some((folder) => folder === unit));
  return { units: [...kept, ...out], chosen: out.flatMap(inside) };
}

/* ------------------------------------------------------------------ saving */

/** The drawings in face.svg, back to front, and what each has to stay in front of. */
const DRAWN: { key: string; piece: Piece; slot: Slot; over?: string[] }[] = [
  { key: 'ear-left', piece: 'ear-left', slot: 'fur' },
  { key: 'ear-left-inner', piece: 'ear-left', slot: 'trim', over: ['ear-left'] },
  { key: 'ear-right', piece: 'ear-right', slot: 'fur' },
  { key: 'ear-right-inner', piece: 'ear-right', slot: 'trim', over: ['ear-right'] },
  { key: 'head', piece: 'head', slot: 'fur', over: ['ear-left', 'ear-right'] },
  { key: 'blaze', piece: 'blaze', slot: 'blaze', over: ['head'] },
  { key: 'muzzle', piece: 'muzzle', slot: 'muzzle', over: ['head', 'blaze'] },
  { key: 'eyes', piece: 'head', slot: 'eye', over: ['head'] },
  { key: 'smile', piece: 'muzzle', slot: 'smile', over: ['muzzle'] },
  { key: 'mouth', piece: 'mouth', slot: 'mouth', over: ['head'] },
];

/**
 * The rabbit as an SVG file: a `<g>` for every group, one path for every color in it.
 * `outline` gives the path data of a drawing. Should a group put something behind what it
 * belongs in front of, the pieces are written one by one instead, so the picture never changes.
 */
export function writeRabbit(units: Unit[], look: Look, outline: (key: string) => string) {
  type Drawing = (typeof DRAWN)[number];
  const order = (drawing: Drawing) => DRAWN.indexOf(drawing);
  const drawn = (pieces: Unit[]) => DRAWN.filter(({ piece }) => pieces.includes(piece));
  const last = (unit: Unit) => Math.max(...drawn(inside(unit)).map(order));
  const colorOf = ({ piece, slot }: Drawing) => look[piece][slot]!;
  const seen: string[] = [];

  const path = (heap: Drawing[]) => {
    seen.push(...heap.map(({ key }) => key));
    const d = heap.map(({ key }) => outline(key)).join('');
    const color = colorOf(heap[0]);
    return heap[0].key === 'smile'
      ? `<path d="${d}" fill="none" stroke="${color}" stroke-width="14" stroke-linecap="round"/>`
      : `<path d="${d}" fill="${color}"/>`;
  };
  const print = (kids: Unit[], merge: boolean): string => {
    const heaps: Drawing[][] = [];
    for (const drawing of drawn(kids)) {
      const same = heaps.find(
        ([first]) =>
          merge &&
          first.key !== 'smile' &&
          drawing.key !== 'smile' &&
          colorOf(first) === colorOf(drawing),
      );
      if (same) same.push(drawing);
      else heaps.push([drawing]);
    }
    return [
      ...kids.filter(isFolder).map((folder) => ({
        at: last(folder),
        write: () => `<g id="${folder.name.replace(' ', '-')}">${print(folder.kids, true)}</g>`,
      })),
      ...heaps.map((heap) => ({ at: order(heap[0]), write: () => path(heap) })),
    ]
      .sort((a, b) => a.at - b.at)
      .map(({ write }) => write())
      .join('');
  };

  let body = print(units, false);
  const right = DRAWN.every(({ key, over = [] }) =>
    over.every((under) => !seen.includes(under) || seen.indexOf(under) < seen.indexOf(key)),
  );
  if (!right) body = print(units.flatMap(inside), false);
  return `<svg xmlns="http://www.w3.org/2000/svg" viewBox="60 180 590 790">${body}</svg>`;
}

/** Where a group rests while the rest of the rabbit is still in pieces, down from home. */
export function restingAt(pieces: Piece[], alone: boolean) {
  if (alone) return 96;
  if (pieces.includes('head')) return 150;
  return pieces.every((piece) => PIECES[piece].name.endsWith('ear')) ? -110 : 0;
}
