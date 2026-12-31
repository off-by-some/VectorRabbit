import type { Shape } from './edit.js';
import { averageOf, type Gradient } from './gradient';

/**
 * Shapes, and what to fill each with. All it takes to draw a picture, and nothing about
 * editing it.
 */
export interface Drawing {
  shapes: readonly Shape[];
  paintOf: (shape: Shape) => string | Gradient;
}

/** One color to stand for a paint. */
export const inOne = (paint: string | Gradient) =>
  typeof paint === 'string' ? paint : averageOf(paint).color;
