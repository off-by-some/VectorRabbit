import { inOne, type Drawing } from '$lib/editing/drawing';
import { makeCanvas } from '$lib/picture/picture';
import { fillWith } from '$lib/picture/vector';
import { pathOf } from '$lib/workspace/editor.svelte';
import { SIZE } from './pictures';

/** The rabbits' PNGs. Small enough to see their pixels, and enough for the tracer to go on. */
const PNG = { width: 80, height: 90 };

/** Draws shapes side by side, with a hairline under them so that no seam shows between two. */
export function paintShapes(pen: CanvasRenderingContext2D, { shapes, paintOf }: Drawing) {
  pen.lineWidth = 1.5;
  for (const shape of shapes) {
    pen.strokeStyle = inOne(paintOf(shape));
    pen.stroke(pathOf(shape));
  }
  for (const shape of shapes) fillWith(pen, pathOf(shape), paintOf(shape));
}

/** The same as a very small PNG. */
function pixelate(drawing: Drawing) {
  const { width, height } = PNG;
  // Drawn large and shrunk, so that no two shapes meet in a pixel with a gap between them.
  const large = makeCanvas(width * 4, height * 4);
  const pen = large.getContext('2d')!;
  pen.scale(large.width / SIZE.width, large.height / SIZE.height);
  paintShapes(pen, drawing);
  const small = makeCanvas(width, height);
  const shrink = small.getContext('2d')!;
  shrink.imageSmoothingQuality = 'high';
  shrink.drawImage(large, 0, 0, width, height);
  return small;
}

/** Draws those pixels where the shapes would be, each with sharp edges. */
export function paintPixels(pen: CanvasRenderingContext2D, drawing: Drawing) {
  pen.imageSmoothingEnabled = false;
  pen.drawImage(pixelate(drawing), 0, 0, SIZE.width, SIZE.height);
}

export const pngOf = (drawing: Drawing) =>
  new Promise<Blob>((done) => {
    pixelate(drawing).toBlob((blob) => done(blob!));
  });
