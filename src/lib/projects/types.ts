import type { EditState } from '$lib/editing/edit.js';

export type Step = 'trace' | 'edit' | 'export';
export type Quality = 'quick' | 'balanced' | 'best';
export type Kind = 'artwork' | 'photo';

export interface PaletteColor {
  hex: string;
  /** 0 to 1; 0 cuts the color out. */
  alpha: number;
}

export interface TraceSettings {
  mode: 'every' | 'palette';
  palette: PaletteColor[];
  /** -10 simple to 10 fine */
  detail: number;
  quality: Quality;
  /** Only when someone disagreed with the guess in `Picture.kind`. */
  kind?: Kind;
}

/** Everything needed to pick up where someone left off, except the picture itself. */
export interface Project {
  id: string;
  name: string;
  created: number;
  updated: number;
  settings: TraceSettings;
  /** What the settings were when `svg` was traced. */
  traced: string;
  svg: string | null;
  shapes: number;
  /** Set once shapes have been changed by hand. */
  edits: { state: EditState; added: string[] } | null;
}

/** The little a shelf of projects needs, kept apart so listing them stays quick. */
export interface ProjectCard {
  id: string;
  name: string;
  updated: number;
  step: Step;
  cover: Blob | null;
  color: string;
  opaque: boolean;
}
