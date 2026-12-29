import { stopsIn } from '$lib/editing/edit.js';
import { makeCanvas } from './picture';

/** A traced picture. The SVG text is the truth; everything on screen is drawn from it. */
export interface Vector {
  svg: string;
  width: number;
  height: number;
  shapes: number;
  /** No holes: every pixel is covered. */
  opaque: boolean;
  /** Made with a palette, so its colors are exact. */
  limited: boolean;
  /** Drawn once, for showing at ordinary sizes. */
  bitmap: HTMLCanvasElement;
}

interface Item {
  fill: boolean;
  paint: string | CanvasGradient;
  path: Path2D;
  alpha: number;
  /** Turns a round gradient into an oval. The path is stored as it was before the turn. */
  stretch?: DOMMatrix;
}

type Gradient = Pick<Item, 'paint' | 'stretch'>;

const items = new WeakMap<Vector, { list: Item[]; line: number }>();

function readGradient(
  row: string,
  pen: CanvasRenderingContext2D,
): (Gradient & { id: string }) | null {
  const kind = /^<(linear|radial)Gradient /.exec(row)?.[1];
  if (!kind) return null;
  const read = (name: string) => new RegExp(` ${name}="([^"]+)"`).exec(row)?.[1] ?? '';
  const [x1, y1, x2, y2, cx, cy, r] = ['x1', 'y1', 'x2', 'y2', 'cx', 'cy', 'r'].map((name) =>
    Number(read(name)),
  );
  const paint =
    kind === 'linear'
      ? pen.createLinearGradient(x1, y1, x2, y2)
      : pen.createRadialGradient(cx, cy, 0, cx, cy, r);
  for (const { at, color, opacity } of stopsIn(row)) {
    paint.addColorStop(at, `rgb(${color.join(' ')} / ${opacity})`);
  }
  const matrix = /matrix\(([^)]+)\)/.exec(read('gradientTransform'))?.[1];
  const stretch = matrix
    ? new DOMMatrix(
        matrix
          .trim()
          .split(/[\s,]+/)
          .map(Number),
      )
    : undefined;
  return { id: read('id'), paint, stretch };
}

function readItems({ svg }: Vector) {
  const pen = document.createElement('canvas').getContext('2d')!;
  const gradients: Record<string, Gradient> = {};
  const list: Item[] = [];

  for (const row of svg.split('\n')) {
    const path = /^<path (fill|stroke)="([^"]+)" d="([^"]*)"(?: fill-opacity="([^"]+)")?/.exec(row);
    if (path) {
      const [, kind, paint, d, alpha = '1'] = path;
      const gradient = paint.startsWith('url') ? gradients[paint.slice(5, -1)] : { paint };
      const { stretch } = gradient;
      const fill = kind === 'fill';
      // The line under a seam would be stretched too, and an opaque picture closes its seams below.
      if (stretch && !fill) continue;
      const shape = new Path2D(stretch ? undefined : d);
      if (stretch) shape.addPath(new Path2D(d), stretch.inverse());
      list.push({ fill, ...gradient, path: shape, alpha: Number(alpha) });
      continue;
    }
    const gradient = readGradient(row, pen);
    if (gradient) gradients[gradient.id] = gradient;
  }
  return { list, line: Number(/stroke-width="([\d.]+)"/.exec(svg)![1]) };
}

export function paintVector(
  context: CanvasRenderingContext2D,
  vector: Vector,
  [x, y, width, height]: [number, number, number, number],
) {
  let read = items.get(vector);
  if (!read) items.set(vector, (read = readItems(vector)));

  context.setTransform(width / vector.width, 0, 0, height / vector.height, x, y);
  context.lineWidth = read.line;
  for (const { fill, paint, path, alpha, stretch } of read.list) {
    context.globalAlpha = alpha;
    if (!fill) {
      context.strokeStyle = paint;
      context.stroke(path);
      continue;
    }
    context.fillStyle = paint;
    if (!stretch) {
      context.fill(path);
      continue;
    }
    context.save();
    context.transform(stretch.a, stretch.b, stretch.c, stretch.d, stretch.e, stretch.f);
    context.fill(path);
    context.restore();
  }
  context.setTransform(1, 0, 0, 1, 0, 0);
  context.globalAlpha = 1;
  if (!vector.opaque) return;

  // Close the faint see-through seams between neighbours.
  context.globalCompositeOperation = 'destination-over';
  for (let i = 0; i < 3; i++) context.drawImage(context.canvas, 0, 0);
  context.globalCompositeOperation = 'source-over';
}

export function renderVector(vector: Vector, width: number, height: number, background = '') {
  const canvas = makeCanvas(width, height);
  const context = canvas.getContext('2d');
  if (!context) return null;
  paintVector(context, vector, [0, 0, canvas.width, canvas.height]);
  if (background) {
    context.globalCompositeOperation = 'destination-over';
    context.fillStyle = background;
    context.fillRect(0, 0, canvas.width, canvas.height);
  }
  return canvas;
}

export function makeVector(
  svg: string,
  about: Pick<Vector, 'opaque' | 'limited' | 'shapes'>,
  size: { width: number; height: number },
  mostPixels: number,
): Vector {
  const [, width, height] = /viewBox="0 0 (\d+) (\d+)"/.exec(svg)!;
  const vector = { ...about, svg, width: +width, height: +height } as Vector;
  const scale = Math.min(2, mostPixels / Math.max(size.width, size.height));
  vector.bitmap = renderVector(vector, size.width * scale, size.height * scale)!;
  return vector;
}
