import { fromHex } from '$lib/editing/palette.js';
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
}

const items = new WeakMap<Vector, { list: Item[]; line: number }>();

function readItems({ svg }: Vector) {
  const pen = document.createElement('canvas').getContext('2d')!;
  const gradients: Record<string, CanvasGradient> = {};
  const list: Item[] = [];

  for (const row of svg.split('\n')) {
    const path = /^<path (fill|stroke)="([^"]+)" d="([^"]*)"(?: fill-opacity="([^"]+)")?/.exec(row);
    if (path) {
      const [, kind, paint, d, alpha = '1'] = path;
      list.push({
        fill: kind === 'fill',
        paint: paint.startsWith('url') ? gradients[paint.slice(5, -1)] : paint,
        path: new Path2D(d),
        alpha: Number(alpha),
      });
      continue;
    }
    const gradient =
      /id="(g\d+)" x1="([^"]+)" y1="([^"]+)" x2="([^"]+)" y2="([^"]+)".*?stop-color="([^"]+)".*?stop-color="([^"]+)"/.exec(
        row,
      );
    if (gradient) {
      const [, id, x1, y1, x2, y2, from, to] = gradient;
      gradients[id] = pen.createLinearGradient(+x1, +y1, +x2, +y2);
      const ends = row.split('<stop ').slice(1);
      const colors = [from, to].map((color, i) => {
        const opacity = /stop-opacity="([^"]+)"/.exec(ends[i])?.[1];
        return opacity ? `rgb(${fromHex(color).join(' ')} / ${opacity})` : color;
      });
      colors.forEach((color, i) => {
        gradients[id].addColorStop(i, color);
      });
    }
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
  for (const { fill, paint, path, alpha } of read.list) {
    context.globalAlpha = alpha;
    if (fill) {
      context.fillStyle = paint;
      context.fill(path);
    } else {
      context.strokeStyle = paint;
      context.stroke(path);
    }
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
