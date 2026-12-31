import type { Box, Gradient } from '$lib/editing/gradient';
import type { Part } from './gait';
import type { Worn } from './pictures';

/** What a shape is filled with, and the box it is in: where its gradient is measured from. */
export interface Painted {
  paint: string | Gradient;
  box: Box;
}

/** What the running rabbit takes after the big one: its paints, by shape, and what it wears. */
export interface Look {
  paints: ReadonlyMap<string, Painted>;
  worn: readonly Worn[];
}

/** The shape that each part of him is painted like, back to front. */
export const BODY: readonly { part: Part; of: string }[] = [
  { part: 'fur', of: 'Fur' },
  { part: 'ear', of: 'Inner left ear' },
  { part: 'eye', of: 'Left eye' },
  { part: 'nose', of: 'Mouth' },
  { part: 'chest', of: 'Cheeks' },
  { part: 'belly', of: 'Cheeks' },
];
