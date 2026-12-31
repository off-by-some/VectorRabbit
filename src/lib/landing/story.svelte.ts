import type { Drawing } from '$lib/editing/drawing';
import {
  colorOf,
  gradientOf,
  group,
  idFrom,
  recolor,
  rename,
  writeSvg,
  type EditState,
  type Shape,
} from '$lib/editing/edit.js';
import { download } from '$lib/picture/export';
import { plural } from '$lib/utils/format';
import { Editor } from '$lib/workspace/editor.svelte';
import type { Look, Painted } from './look';
import {
  DRESSED,
  paintIn,
  PALETTES,
  PICKED,
  RABBITS,
  readRabbit,
  type Palette,
  type Rabbit,
} from './pictures';

/** The parts of the page where shapes are picked. Each keeps its own selection. */
type Bench = keyof typeof PICKED;
const BENCHES = Object.keys(PICKED) as Bench[];

/** One rabbit, changed on the way down the landing page and taken home at the end. */
export class StoryRabbit {
  rabbit = $state.raw<Rabbit>(RABBITS[0]);
  palette = $state.raw<Palette>(PALETTES[0]);
  readonly #reading = $derived(readRabbit(this.rabbit));
  /** Several editors of one drawing: a change made in any of them shows in all. */
  editors = $state.raw(this.#open(RABBITS[0]));

  /** The rabbit as it is now. */
  readonly drawing = $derived.by<Drawing>(() => {
    const { visible, paintOf } = this.editors.color;
    return { shapes: visible.shapes, paintOf };
  });
  /** The same, for the one who runs about under the page. */
  readonly look = $derived.by<Look>(() => {
    const { shapes, paintOf } = this.drawing;
    const { names } = this.#reading;
    const paints = new Map<string, Painted>();
    for (const shape of shapes)
      for (const { d, box } of shape.parts ?? [shape])
        paints.set(names.get(d)!, { paint: paintOf(shape), box });
    return { paints, worn: this.rabbit.worn };
  });
  /** A picture of its own: the rabbit as it is now, with every shape apart again. */
  readonly copy = $derived.by<Rabbit>(() => {
    const { doc, visible } = this.editors.color;
    const { names } = this.#reading;
    const shapes = visible.shapes
      .flatMap((shape) => shape.parts ?? [shape])
      .map((shape) => ({ ...shape, group: null }));
    const svg = writeSvg(doc, { shapes, groups: [], cut: false }).replace(
      /^<path fill="[^"]+" d="([^"]+)"/gm,
      (row, d: string) => `${row} data-name="${names.get(d)!}"`,
    );
    return { ...this.rabbit, svg };
  });

  #open(rabbit: Rabbit): Record<Bench, Editor> {
    const { names, groups } = readRabbit(rabbit);
    const open = (bench: Bench) => {
      const editor = new Editor(rabbit.svg, null, null, () => this.#share(bench));
      let state = editor.state;
      const mine = (shapes: Shape[]) =>
        state.shapes.filter((shape) => shapes.some(({ d }) => d === shape.d));
      for (const { name, shapes } of groups) {
        const made = group(editor.doc, state, mine(shapes));
        state = rename(made.state, made.id!, name);
      }
      editor.adopt(state);
      const wanted: readonly string[] = PICKED[bench];
      editor.select(state.shapes.filter(({ d }) => wanted.includes(names.get(d)!)));
      // The color at the end of a gradient is the one that shows most.
      if (editor.gradient) editor.pickStop(editor.gradient.stops.length - 1);
      return editor;
    };
    const editors = { group: open('group'), color: open('color'), depth: open('depth') };
    // One drawing from the start, and not three that look the same.
    for (const bench of BENCHES) editors[bench].adopt(editors.group.state);
    return editors;
  }

  #share(from: Bench) {
    const { state } = this.editors[from];
    const other = BENCHES.find((bench) => bench !== from)!;
    this.#remember(this.editors[other].state, state);
    this.#showAll(state);
  }
  #showAll(state: EditState) {
    for (const bench of BENCHES) this.editors[bench].adopt(state);
  }

  /** What was there before each change, so that nothing done on the way down is final. */
  #past = $state.raw<{ state: EditState; palette: Palette }[]>([]);
  readonly canUndo = $derived(this.#past.length > 0);
  /** Names, and what is hidden, are changed back where they were changed. */
  #remember(before: EditState, now: EditState) {
    if (before.shapes === now.shapes) return;
    this.#past = [...this.#past, { state: before, palette: this.palette }];
  }
  undo = () => {
    const last = this.#past.at(-1);
    if (!last) return;
    this.#past = this.#past.slice(0, -1);
    this.palette = last.palette;
    this.#showAll(last.state);
  };

  /** Starts over with another picture. */
  start = (rabbit: Rabbit) => {
    this.rabbit = rabbit;
    this.palette = PALETTES[0];
    this.#past = [];
    this.editors = this.#open(rabbit);
  };

  /** Dresses the rabbit. Shapes that a group made into one wear one color. */
  wear = (palette: Palette) => {
    const { doc, state: before } = this.editors.color;
    let state = before;
    const toWear = (shape: Shape) => {
      const [lead] = shape.parts ?? [shape];
      const worn = DRESSED.has(this.#reading.names.get(lead.d)!);
      return worn ? paintIn(this.#reading, palette, lead) : shape.paint;
    };
    for (const paint of new Set(state.shapes.map(toWear))) {
      const list = state.shapes.filter((shape) => shape.paint !== paint && toWear(shape) === paint);
      if (list.length) state = recolor(doc, state, list, paint).state;
    }
    this.#remember(before, state);
    this.palette = palette;
    this.#showAll(state);
  };

  /** Groups what is picked. A whole face is called one. */
  join = () => {
    const editor = this.editors.group;
    const { names } = this.#reading;
    const all = editor.list.flatMap((shape) => shape.parts ?? [shape]);
    const face = all.every(({ d }) => PICKED.group.includes(names.get(d)!));
    const known = new Set(editor.state.groups.map(({ id }) => id));
    editor.group();
    const made = editor.state.groups.find(({ id }) => !known.has(id));
    if (face && made) editor.rename(made, 'Face');
  };

  nameOf = (shape: Shape) => {
    const { names } = this.#reading;
    const [lead, ...rest] = shape.parts ?? [shape];
    const name = names.get(lead.d) ?? 'Shape';
    return rest.length ? `${name} and ${rest.length} more` : name;
  };
  /** The id of the group that is picked, if exactly one is. */
  readonly tag = $derived.by(() => {
    const { whole } = this.editors.group;
    return whole && idFrom(whole.name);
  });

  /** What the tools for a selection will change. */
  titleOf = ({ list, whole }: Editor) => {
    if (!list.length) return 'Nothing selected';
    if (list.length === 1) return this.nameOf(list[0]);
    return whole?.name ?? plural(list.length, 'shape');
  };

  save = () => {
    download(new Blob([this.editors.color.svg], { type: 'image/svg+xml' }), 'my-rabbit.svg');
  };
}

/** A rabbit nobody has changed, in any palette. */
export function drawingOf(rabbit: Rabbit, palette: Palette = PALETTES[0]): Drawing {
  const reading = readRabbit(rabbit);
  const { doc } = reading;
  return {
    shapes: doc.first.shapes,
    paintOf: (shape) => {
      const paint = paintIn(reading, palette, shape);
      return gradientOf(doc, { paint }) ?? colorOf(doc, { paint });
    },
  };
}
