import { inCss, matrixOf, reachOf, readGradient, type Gradient } from '$lib/editing/gradient';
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

type Ink = Pick<Item, 'paint' | 'stretch'>;

const items = new WeakMap<Vector, { list: Item[]; line: number }>();

function inkFor(pen: CanvasRenderingContext2D, gradient: Gradient): Ink {
  const { kind, from, to, width, stops } = gradient;
  const reach = reachOf(gradient);
  const oval = kind === 'round' && Math.abs(reach - width) >= 0.01;
  const paint =
    kind === 'straight'
      ? pen.createLinearGradient(...from, ...to)
      : oval
        ? pen.createRadialGradient(0, 0, 0, 0, 0, 1)
        : pen.createRadialGradient(...from, 0, ...from, reach);
  for (const stop of stops) paint.addColorStop(stop.at, inCss(stop));
  return { paint, stretch: oval ? new DOMMatrix(matrixOf(gradient)) : undefined };
}

function stretched(path: Path2D, stretch: DOMMatrix) {
  const shape = new Path2D();
  shape.addPath(path, stretch.inverse());
  return shape;
}

function fillStretched(
  pen: CanvasRenderingContext2D,
  path: Path2D,
  { a, b, c, d, e, f }: DOMMatrix,
) {
  pen.save();
  pen.transform(a, b, c, d, e, f);
  pen.fill(path);
  pen.restore();
}

/** Fills a path with a CSS color, or with a gradient. */
export function fillWith(pen: CanvasRenderingContext2D, path: Path2D, color: string | Gradient) {
  const { paint, stretch }: Ink = typeof color === 'string' ? { paint: color } : inkFor(pen, color);
  pen.fillStyle = paint;
  if (stretch) fillStretched(pen, stretched(path, stretch), stretch);
  else pen.fill(path);
}

function readItems({ svg }: Vector) {
  const pen = document.createElement('canvas').getContext('2d')!;
  const gradients: Record<string, Ink> = {};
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
      const shape = new Path2D(d);
      list.push({
        fill,
        ...gradient,
        path: stretch ? stretched(shape, stretch) : shape,
        alpha: Number(alpha),
      });
      continue;
    }
    const id = /^<(?:linear|radial)Gradient id="([^"]+)"/.exec(row)?.[1];
    if (id) gradients[id] = inkFor(pen, readGradient(row));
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
    if (stretch) fillStretched(context, path, stretch);
    else context.fill(path);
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
