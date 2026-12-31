import {
  canGroup,
  chainOf,
  colorOf,
  gradientOf,
  group,
  hasGradient,
  inside,
  members,
  readDoc,
  recolor,
  remove,
  rename,
  sameColor,
  sameShapes,
  setHidden,
  shown,
  ungroup,
  unitOf,
  withGroups,
  writeSvg,
  type Change,
  type Doc,
  type EditState,
  type Group,
  type Seed,
  type Shape,
} from '$lib/editing/edit.js';
import { refitted, withColor, writeGradient, type Gradient } from '$lib/editing/gradient';
import { readShade, writeShade, type Shade } from '$lib/editing/shade';
import { lookOf, shownGradients, solidsIn, wearing, type Ink } from '$lib/editing/inks';
import { plural } from '$lib/utils/format';

export type Tool = 'shape' | 'color' | 'hand';
export type Box = [number, number, number, number];

/** How a click changes what is already selected. */
export type Pick = 'replace' | 'toggle' | 'remove';

type Painted = Parameters<typeof gradientOf>[1];

interface Moment {
  state: EditState;
  picked: Set<Shape>;
  seeds: Seed[];
  entered: number | null;
  what: string;
}

const MOST_STEPS = 300;
const paths = new WeakMap<Shape, Path2D>();

export function pathOf(shape: Shape) {
  let path = paths.get(shape);
  if (!path) paths.set(shape, (path = new Path2D(shape.d)));
  return path;
}

export const boxOf = (shapes: Iterable<Shape>): Box => {
  const box: Box = [Infinity, Infinity, -Infinity, -Infinity];
  for (const { box: b } of shapes) {
    box[0] = Math.min(box[0], b[0]);
    box[1] = Math.min(box[1], b[1]);
    box[2] = Math.max(box[2], b[2]);
    box[3] = Math.max(box[3], b[3]);
  }
  return box;
};

const pen =
  typeof document === 'undefined' ? null : document.createElement('canvas').getContext('2d');

/**
 * What is selected, and what has been done. The rules for grouping and merging live in
 * lib/editing/edit.js; this keeps their results, their history, and what the pointer means.
 */
export class Editor {
  readonly doc: Doc;
  state = $state.raw<EditState>({ shapes: [], groups: [], cut: false });
  picked = $state.raw<Set<Shape>>(new Set());
  tool = $state<Tool>('shape');
  /** How loosely colors match, from 0 (exact) to 40. */
  reach = $state(3);
  /** What a click would select right now. */
  offered = $state.raw<Shape[]>([]);
  /** A paint shown on the selection but not applied yet: a hex color, or a gradient's text. */
  trial = $state<string | null>(null);
  #stop = $state(0);
  /** While one color is made darker and lighter. Black and white have no hue of their own. */
  #shade = $state.raw<Shade | null>(null);
  /** Colors mixed by hand, kept in the popover. */
  added = $state.raw<string[]>([]);
  note = $state('');

  #past = $state.raw<Moment[]>([]);
  #future = $state.raw<Moment[]>([]);
  #seeds: Seed[] = [];
  #entered: number | null = null;
  #running = '';
  #onedit: () => void;

  readonly visible = $derived(shown(this.state));
  readonly list = $derived([...this.picked]);
  readonly changed = $derived.by(() => this.state !== this.doc.first);
  readonly canUndo = $derived(this.#past.length > 0);
  readonly canRedo = $derived(this.#future.length > 0);
  readonly canGroup = $derived(canGroup(this.state, this.list));
  readonly canUngroup = $derived(this.list.some((shape) => shape.group !== null));
  /** The group that is selected, if all of one is and nothing else. */
  readonly whole = $derived.by(() => {
    const { groups } = this.state;
    return groups.find(({ id }) => {
      const all = this.membersOf(id);
      return all.length === this.picked.size && all.every((shape) => this.picked.has(shape));
    });
  });
  /** The selection's paints, the largest first. */
  readonly paints = $derived.by(() => {
    const area = new Map<string, number>();
    for (const { paint, area: size } of this.list) area.set(paint, (area.get(paint) ?? 0) + size);
    return [...area].sort((a, b) => b[1] - a[1]).map(([paint]) => paint);
  });
  readonly mixed = $derived(this.paints.length > 1 && !this.trial);
  /** The gradient that everything selected shares. */
  readonly gradient = $derived.by(() => {
    const paint = this.trial ?? (this.paints.length === 1 ? this.paints[0] : null);
    return paint ? gradientOf(this.doc, { paint }) : null;
  });
  /** Which color of the gradient the color controls change. */
  readonly stop = $derived(Math.min(this.#stop, (this.gradient?.stops.length ?? 1) - 1));
  /** The one color on show: of the selection, or of its gradient. */
  readonly color = $derived.by(() => {
    if (this.gradient) return this.gradient.stops[this.stop].color;
    const paint = this.trial ?? this.paints[0];
    return paint ? this.colorOf({ paint }) : '#808080';
  });

  /** Whether everything selected has one fill, solid or not. The fill tools show while it does. */
  readonly even = $derived(this.paints.length === 1);
  /** That one color, as something to make darker or lighter. */
  readonly shade = $derived(
    this.#shade && writeShade(this.#shade) === this.color ? this.#shade : readShade(this.color),
  );

  readonly #solids: string[];
  /** The squares: the picture's solid colors, its gradients, and what was mixed by hand. */
  readonly inks = $derived.by<Ink[]>(() => {
    const solid = (paint: string): Ink => ({ paint, gradient: null });
    return [
      ...this.#solids.map(solid),
      ...shownGradients(this.doc, this.visible, this.#solids.length, this.#held),
      ...this.added.filter((hex) => !this.#solids.includes(hex)).map(solid),
    ];
  });
  readonly ink = $derived.by(() => {
    if (this.paints.length !== 1) return -1;
    const look = this.#held && lookOf(this.#held);
    const hex = this.colorOf({ paint: this.paints[0] });
    return this.inks.findIndex(({ paint, gradient }) =>
      gradient ? lookOf(gradient) === look : !look && paint === hex,
    );
  });

  constructor(
    svg: string,
    saved: { state: EditState; added: string[] } | null,
    /** The colors it was traced with, if they were chosen. */
    palette: string[] | null,
    onedit: () => void,
  ) {
    this.doc = readDoc(svg);
    this.#solids = palette ?? solidsIn(this.doc);
    this.state = saved?.state ?? this.doc.first;
    this.added = saved?.added ?? [];
    this.#onedit = onedit;
  }

  get svg() {
    return writeSvg(this.doc, this.state);
  }
  colorOf = (shape: Painted) => colorOf(this.doc, shape);
  /** What to fill a shape with: a hex color, or its gradient. */
  paintOf = (shape: Painted) => gradientOf(this.doc, shape) ?? this.colorOf(shape);
  /** The selection's gradient as it is, whatever is being tried on. */
  get #held() {
    return this.paints.length === 1 ? gradientOf(this.doc, { paint: this.paints[0] }) : null;
  }
  membersOf(id: number) {
    return members(this.state, id);
  }

  shapeAt(x: number, y: number) {
    return this.visible.shapes.find(
      (shape) =>
        shape.box[0] <= x &&
        shape.box[1] <= y &&
        shape.box[2] >= x &&
        shape.box[3] >= y &&
        pen!.isPointInPath(pathOf(shape), x, y),
    );
  }

  /* ---------------------------------------------------------- selecting */

  #reachedFrom(shape: Shape, entered = this.#entered) {
    return this.tool === 'color'
      ? sameColor(this.doc, this.visible, shape, this.reach)
      : withGroups(this.state, [shape], entered);
  }

  select(
    shapes: Iterable<Shape>,
    {
      entered = null,
      run = '',
      seeds = [],
    }: { entered?: number | null; run?: string; seeds?: Seed[] } = {},
  ) {
    const next = new Set(shapes);
    const same = next.size === this.picked.size && [...next].every((s) => this.picked.has(s));
    if (!same && !(run && run === this.#running)) this.#record('Selection');
    this.#running = run;
    this.picked = next;
    this.#seeds = seeds;
    this.#entered = entered;
    this.offered = [];
    this.trial = null;
    this.#stop = 0;
    this.#shade = null;
    this.note = '';
  }

  /** A click. `again` is the second click of a double, which goes one group further in. */
  pick(x: number, y: number, how: Pick, again: boolean) {
    this.pickShape(this.shapeAt(x, y), how, again);
  }
  /** The same, for a shape that is known already. Nothing at all is what is beside the shapes. */
  pickShape(shape: Shape | undefined, how: Pick, again: boolean) {
    const seed = shape && this.tool === 'color' ? [{ shape, reach: this.reach }] : [];

    let entered: number | null = null;
    if (this.tool === 'shape') {
      const chain: number[] = shape ? chainOf(this.state, shape.group) : [];
      if (this.#entered !== null && chain.includes(this.#entered)) entered = this.#entered;
      if (again && shape && how === 'replace')
        entered = unitOf(this.state, shape, entered) ?? entered;
    }

    const reached = shape ? this.#reachedFrom(shape, entered) : [];
    if (how === 'replace') {
      this.select(reached, { entered, seeds: seed });
      return;
    }
    if (!shape) return;
    const next = new Set(this.picked);
    const out = how === 'remove' || next.has(shape);
    for (const s of reached) {
      if (out) next.delete(s);
      else next.add(s);
    }
    const seeds = out ? this.#seeds.filter((s) => next.has(s.shape)) : [...this.#seeds, ...seed];
    this.select(next, { entered, seeds });
  }

  /** Everything inside a dragged box. */
  pickBox(box: Box, how: Pick) {
    let reached = inside(this.visible, box);
    const seeds: Seed[] = [];
    if (this.tool === 'color') {
      const all = new Set<Shape>();
      for (const shape of reached) {
        if (all.has(shape)) continue;
        seeds.push({ shape, reach: this.reach });
        for (const s of this.#reachedFrom(shape)) all.add(s);
      }
      reached = [...all];
    } else reached = withGroups(this.state, reached, this.#entered);

    const entered = this.#entered;
    if (how === 'remove') {
      const out = new Set(reached);
      const next = new Set(this.list.filter((shape) => !out.has(shape)));
      this.select(next, { entered, seeds: this.#seeds.filter((s) => next.has(s.shape)) });
    } else if (how === 'toggle') {
      this.select([...this.picked, ...reached], { entered, seeds: [...this.#seeds, ...seeds] });
    } else this.select(reached, { entered, seeds });
  }

  /** Show what a click here would take. */
  hover(x: number, y: number) {
    const shape = this.tool === 'hand' ? undefined : this.shapeAt(x, y);
    this.offer(shape ? this.#reachedFrom(shape) : []);
  }
  offer(shapes: Shape[]) {
    if (shapes.length === this.offered.length && shapes.every((s, i) => s === this.offered[i]))
      return;
    this.offered = shapes;
  }

  /** The match slider: every color picked with it is matched again, in one step to undo. */
  setReach(reach: number) {
    this.reach = reach;
    if (!this.#seeds.length) return;
    const match = (seeds: Seed[]) =>
      new Set(seeds.flatMap((s) => sameColor(this.doc, this.visible, s.shape, s.reach)));
    const before = match(this.#seeds);
    const seeds = this.#seeds.map(({ shape }) => ({ shape, reach }));
    const kept = this.list.filter((shape) => !before.has(shape));
    this.select([...kept, ...match(seeds)], { run: 'reach', seeds });
    this.note = `${plural(this.picked.size, 'shape')} selected`;
  }

  selectAll = () => {
    this.select(this.visible.shapes);
  };
  selectNone = () => {
    this.select([]);
  };
  invert = () => {
    this.select(this.visible.shapes.filter((shape) => !this.picked.has(shape)));
  };

  /* ----------------------------------------------------------- changing */

  #moment(what: string): Moment {
    const { state, picked } = this;
    return { state, picked, seeds: this.#seeds, entered: this.#entered, what };
  }
  #record(what: string) {
    this.#past = [...this.#past, this.#moment(what)].slice(-MOST_STEPS);
    this.#future = [];
  }
  #change(what: string, { state, picked }: Change, entered: number | null = null) {
    this.#record(what);
    this.#running = '';
    this.#entered = entered;
    this.#seeds = [];
    this.state = state;
    this.picked = new Set(picked);
    this.offered = [];
    this.trial = null;
    this.#onedit();
  }
  /** Takes up changes made in another editor of the same drawing. What is selected here stays selected. */
  adopt(state: EditState) {
    if (state === this.state) return;
    this.picked = new Set(sameShapes(state, this.picked));
    this.state = state;
    this.#past = [];
    this.#future = [];
    this.offered = [];
    this.trial = null;
  }

  #travel(from: Moment[], what: string): [Moment[], Moment] | undefined {
    const next = from.at(-1);
    if (!next) return;
    const now = this.#moment(next.what);
    const edited = next.state !== this.state;
    this.state = next.state;
    this.picked = next.picked;
    this.#seeds = next.seeds;
    this.#entered = next.entered;
    this.#running = '';
    this.offered = [];
    this.trial = null;
    this.note = `${what}: ${next.what.toLowerCase()}`;
    if (edited) this.#onedit();
    return [from.slice(0, -1), now];
  }

  /** The selection is part of every step. */
  undo = () => {
    const done = this.#travel(this.#past, 'Undone');
    if (!done) return;
    this.#past = done[0];
    this.#future = [...this.#future, done[1]];
  };
  redo = () => {
    const done = this.#travel(this.#future, 'Redone');
    if (!done) return;
    this.#future = done[0];
    this.#past = [...this.#past, done[1]];
  };

  group = () => {
    const { list } = this;
    if (!this.canGroup) return;
    const made = group(this.doc, this.state, list, this.#seeds);
    const after = made.picked.length;
    const gradients = made.picked.filter((shape) => hasGradient(this.doc, [shape])).length;
    const above = chainOf(made.state, made.id);
    const stay =
      this.#entered !== null && above.includes(this.#entered) && made.id !== this.#entered;
    this.#change('Group', made, stay ? this.#entered : null);
    this.note =
      after < list.length
        ? `Grouped. ${plural(list.length, 'shape')} merged into ${after.toLocaleString('en')}${
            gradients > 1 ? ', gradients kept apart' : ''
          }`
        : 'Grouped';
  };
  ungroup = () => {
    if (!this.canUngroup) return;
    const made = ungroup(this.doc, this.state, this.list);
    this.#change('Ungroup', made);
    this.note = `Ungrouped into ${plural(made.picked.length, 'shape')}`;
  };
  remove = () => {
    const count = this.picked.size;
    if (!count) return;
    this.#change('Remove', remove(this.state, this.list));
    this.note = `Removed ${plural(count, 'shape')}`;
  };

  /** What a color means for the selection: with a gradient in hand, it goes to one of its stops. */
  #paintFrom({ paint, gradient }: Ink) {
    if (gradient) {
      const from = this.state.shapes.filter((shape) => shape.paint === paint);
      return writeGradient(refitted(gradient, boxOf(from), boxOf(this.list)));
    }
    return this.#held ? writeGradient(withColor(this.#held, this.stop, paint)) : paint;
  }
  /** Shows a color on the selection, or with nothing selected, what has it. */
  try(ink: Ink | null) {
    if (this.picked.size) this.trial = ink && this.#paintFrom(ink);
    else this.offer(ink ? wearing(this.doc, this.visible, ink) : []);
  }
  /** Gives the selection a color. With nothing selected, selects what has it. */
  use(ink: Ink) {
    if (this.picked.size) {
      if (ink !== this.inks[this.ink]) this.#paint(this.#paintFrom(ink));
      return;
    }
    const found = wearing(this.doc, this.visible, ink);
    this.select(found);
    if (!found.length) this.note = 'No shape has this color';
  }
  tryColor(hex: string | null) {
    this.try(hex ? { paint: hex, gradient: null } : null);
  }
  /** A color from outside the squares. It joins them, unless it is only part of a gradient. */
  useColor(hex: string) {
    if (!this.#held && !this.added.includes(hex)) this.added = [...this.added, hex];
    this.#paint(this.#paintFrom({ paint: hex, gradient: null }));
  }

  pickStop(index: number) {
    this.#stop = index;
  }
  tryGradient(gradient: Gradient) {
    this.trial = writeGradient(gradient);
  }
  setGradient(gradient: Gradient) {
    this.trial = writeGradient(gradient);
    this.settle();
  }
  /** Shows the one color darker or lighter, from 0 to 1. */
  tryLight(light: number) {
    this.#shade = { ...this.shade, light: Math.min(Math.max(light, 0), 1) };
    this.trial = writeShade(this.#shade);
  }
  /** Turns a gradient into the one color in hand. */
  flatten() {
    this.#paint(this.color);
  }
  /** Keeps what is being tried on, at the end of a drag. */
  settle() {
    if (this.trial) this.#paint(this.trial, this.gradient ? 'Gradient' : 'Color');
  }

  #paint(paint: string, what = 'Color') {
    this.trial = null;
    const count = this.picked.size;
    const held = this.paints.length === 1 ? this.paints[0] : null;
    const same =
      held && (gradientOf(this.doc, { paint: held }) ? held : this.colorOf({ paint: held }));
    if (!count || same === paint) return;
    const made = recolor(this.doc, this.state, this.list, paint);
    this.#change(what, made, this.#entered);
    this.note =
      made.picked.length < count
        ? `Colored, and ${plural(count, 'shape')} merged into ${made.picked.length.toLocaleString('en')}`
        : what === 'Color'
          ? `Colored ${plural(count, 'shape')}`
          : ''; // A gradient shows what happened to it by itself.
  }
  setHidden(target: Group, hidden: boolean) {
    const gone = new Set(this.membersOf(target.id));
    const state = setHidden(this.state, target.id, hidden);
    const picked = this.list.filter((shape) => !gone.has(shape));
    this.#change(hidden ? 'Hide' : 'Show', { state, picked });
    this.note = hidden
      ? `${target.name} is hidden, and left out when you save`
      : `${target.name} is back`;
  }
  rename(target: Group, name: string) {
    const text = name.trim();
    if (!text || text === target.name) return;
    const state = rename(this.state, target.id, text);
    this.#change('Rename', { state, picked: this.list }, this.#entered);
  }
}
