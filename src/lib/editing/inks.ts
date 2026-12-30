// The colors a traced picture is made of, for the squares in the editor.
import { colorOf, gradientOf, SAME, type Doc, type EditState } from './edit.js';
import { cssOf, type Gradient } from './gradient';
import { fromHex, suggestPalettes, toLab } from './palette.js';

/** How many squares the picture itself fills. Gradients get up to half, if solid colors need the rest. */
const SQUARES = 12;

export interface Ink {
  /** A hex color, or the paint of a shape that has this gradient. */
  paint: string;
  gradient: Gradient | null;
}

const far = (a: string, b: string) => {
  const [p, q] = [a, b].map((hex) => toLab(fromHex(hex)));
  return Math.hypot(p[0] - q[0], p[1] - q[1], p[2] - q[2]);
};

const looks = new WeakMap<Gradient, string>();
/** Two gradients look alike if they have the same colors, wherever they are in the picture. */
export function lookOf(gradient: Gradient) {
  let look = looks.get(gradient);
  if (!look) {
    look = `${gradient.kind} ${cssOf({ ...gradient, kind: 'round' })}`;
    looks.set(gradient, look);
  }
  return look;
}

/** Every gradient in use, the largest first. */
export function gradientsIn(doc: Doc, { shapes }: EditState): (Ink & { gradient: Gradient })[] {
  const found = new Map<string, { paint: string; gradient: Gradient; area: number }>();
  for (const shape of shapes) {
    const gradient = gradientOf(doc, shape);
    if (!gradient) continue;
    const look = lookOf(gradient);
    const known = found.get(look);
    if (known) known.area += shape.area;
    else found.set(look, { paint: shape.paint, gradient, area: shape.area });
  }
  return [...found.values()].sort((a, b) => b.area - a.area);
}

/**
 * The solid colors that sum up a trace, the largest first. All of them are really in it, so
 * choosing one always finds its shapes.
 */
export function solidsIn(doc: Doc) {
  const area = new Map<string, number>();
  for (const shape of doc.first.shapes) {
    if (gradientOf(doc, shape)) continue;
    const hex = colorOf(doc, shape);
    area.set(hex, (area.get(hex) ?? 0) + shape.area);
  }
  const ranked = [...area].sort((a, b) => b[1] - a[1]).map(([hex]) => hex);
  const most = SQUARES - Math.min(SQUARES / 2, gradientsIn(doc, doc.first).length);
  // Roots, so small bright accents count too.
  const samples = ranked
    .slice(0, 700)
    .map((hex) => ({ w: Math.sqrt(area.get(hex)!), lab: toLab(fromHex(hex)) }));
  const summed = suggestPalettes(samples, most).at(-1) ?? ranked.slice(0, 1);
  const nearest = summed.map((hex) => ranked.reduce((a, b) => (far(b, hex) < far(a, hex) ? b : a)));
  return ranked.filter((hex) => nearest.includes(hex));
}

/** As many gradients as there is room for. The one in hand is always among them. */
export function shownGradients(doc: Doc, state: EditState, solids: number, held: Gradient | null) {
  const all = gradientsIn(doc, state);
  const room = Math.max(SQUARES - solids, SQUARES / 2);
  const look = held && lookOf(held);
  const at = all.findIndex(({ gradient }) => lookOf(gradient) === look);
  return at < room ? all.slice(0, room) : [...all.slice(0, room - 1), all[at]];
}

/** The shapes that have a color or a gradient. */
export function wearing(doc: Doc, { shapes }: EditState, ink: Ink) {
  const look = ink.gradient && lookOf(ink.gradient);
  return shapes.filter((shape) => {
    const gradient = gradientOf(doc, shape);
    if (gradient) return lookOf(gradient) === look;
    return !look && far(colorOf(doc, shape), ink.paint) <= SAME;
  });
}
