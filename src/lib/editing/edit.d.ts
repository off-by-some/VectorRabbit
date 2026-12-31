// Types for edit.js, which is plain JavaScript.
import type { Gradient } from './gradient';

export interface Shape {
  loops: number[][];
  /** The outline, as SVG path data. */
  d: string;
  /** left, top, right, bottom */
  box: [number, number, number, number];
  area: number;
  /** A hex color, url(#gradient) for one the tracer found, or the text of one made since. */
  paint: string;
  alpha: number;
  group: number | null;
  /** What it was merged from. */
  parts: Shape[] | null;
}
export interface Group {
  id: number;
  name: string;
  hidden: boolean;
  parent: number | null;
}
export interface EditState {
  shapes: Shape[];
  groups: Group[];
  cut: boolean;
}
export interface Doc {
  first: EditState;
}
export interface Seed {
  shape: Shape;
  reach: number;
}
export interface Change {
  state: EditState;
  picked: Shape[];
}

export function readDoc(svg: string): Doc;
/** A group's name, as the id it has in a file. */
export function idFrom(name: string): string;
export function writeSvg(doc: Doc, state: EditState): string;
export function chainOf(state: EditState, id: number | null): number[];
export function members(state: EditState, id: number): Shape[];
export function isAway(state: EditState, id: number | null): boolean;
export function shown(state: EditState): EditState;
export function unitOf(state: EditState, shape: Shape, entered?: number | null): number | null;
/** A solid color, or the average of a gradient. */
export function colorOf(doc: Doc, shape: Pick<Shape, 'paint'>): string;
export function gradientOf(doc: Doc, shape: Pick<Shape, 'paint'>): Gradient | null;
export function sameColor(doc: Doc, state: EditState, shape: Shape, reach?: number): Shape[];
export function withGroups(state: EditState, list: Shape[], entered?: number | null): Shape[];
/** How far apart two colors can be, in CIELAB, and still look the same. */
export const SAME: number;
export function inside(state: EditState, box: [number, number, number, number]): Shape[];
export function canGroup(state: EditState, list: Shape[]): boolean;
export function group(
  doc: Doc,
  state: EditState,
  list: Shape[],
  seeds?: Seed[],
): Change & { id: number | null };
export function ungroup(doc: Doc, state: EditState, list: Shape[]): Change;
/** `ink` is a hex color, or the text of a gradient. */
export function recolor(doc: Doc, state: EditState, list: Shape[], ink: string): Change;
/** Where these shapes are now, after changes made elsewhere. */
export function sameShapes(state: EditState, list: Iterable<Shape>): Shape[];
export function remove(state: EditState, list: Shape[]): Change;
export function hasGradient(doc: Doc, list: Shape[]): boolean;
export function pieces(list: Shape[]): number;
export function setHidden(state: EditState, id: number, hidden: boolean): EditState;
export function rename(state: EditState, id: number, name: string): EditState;
