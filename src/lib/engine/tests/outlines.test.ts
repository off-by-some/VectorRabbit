import { readDoc } from '$lib/editing/edit.js';
import type { Sharp } from 'sharp';
import { describe, expect, it } from 'vitest';
import { asJpg, draw, trace } from './tracer';

type Point = [x: number, y: number];

const SIZE = 160;
const CENTER = SIZE / 2;
const TURN = 2 * Math.PI;
const WHITE = '<rect width="100%" height="100%" fill="#fff"/>';

const pictureOf = (outline: Point[]) =>
  draw(SIZE, SIZE, `${WHITE}<path d="M${outline.join('L')}Z" fill="#26394f"/>`);

/* Outlines as many points, most of them from their distance to the middle. */
const around = (radius: (angle: number) => number) =>
  Array.from({ length: 1440 }, (_, i): Point => {
    const angle = (TURN * i) / 1440;
    const r = radius(angle);
    return [CENTER + r * Math.cos(angle), CENTER + r * Math.sin(angle)];
  });
const ellipse = (a: number, b: number) =>
  around((t) => (a * b) / Math.hypot(b * Math.cos(t), a * Math.sin(t)));
const squircle = (n: number, a: number) =>
  around((t) => a / (Math.abs(Math.cos(t)) ** n + Math.abs(Math.sin(t)) ** n) ** (1 / n));
const regular = (n: number, r: number) =>
  Array.from({ length: n }, (_, i): Point => {
    const angle = 0.3 + (TURN * i) / n;
    return [CENTER + r * Math.cos(angle), CENTER + r * Math.sin(angle)];
  });

/** From a point to the nearest side. */
const distance = (outline: Point[], [px, py]: Point) =>
  Math.min(
    ...outline.map(([x, y], i) => {
      const [u, v] = outline[(i + 1) % outline.length];
      const [dx, dy] = [u - x, v - y];
      const t = Math.min(Math.max(((px - x) * dx + (py - y) * dy) / (dx * dx + dy * dy), 0), 1);
      return Math.hypot(x + dx * t - px, y + dy * t - py);
    }),
  );

/** Points along SVG path data as the tracer writes it: M, l and c only. */
function pointsAlong(d: string) {
  const found: Point[] = [];
  let [x, y] = [0, 0];
  for (const [, letter, text] of d.matchAll(/([Mlc])([^Mlcz]*)/g)) {
    const n = (text.match(/-?(?:\d+\.?\d*|\.\d+)/g) ?? []).map(Number);
    if (letter === 'M') {
      [x, y] = n;
      continue;
    }
    const [x1, y1, x2, y2, x3, y3] = letter === 'c' ? n : [0, 0, n[0], n[1], n[0], n[1]];
    for (let i = 0; i < 12; i++) {
      const t = i / 12;
      const [b, c, e] = [3 * t * (1 - t) ** 2, 3 * t * t * (1 - t), t ** 3];
      found.push([x + b * x1 + c * x2 + e * x3, y + b * y1 + c * y2 + e * y3]);
    }
    [x, y] = [x + x3, y + y3];
  }
  return found;
}

/** How far the traced outline is from the true one, in pixels. */
async function strayed(outline: Point[], picture: Sharp) {
  const { svg } = await trace(picture);
  const shape = readDoc(svg).first.shapes.find(({ paint }) => paint.startsWith('#2'))!;
  const far = pointsAlong(shape.d).map((point) => distance(outline, point));
  return { most: Math.max(...far), average: far.reduce((a, b) => a + b) / far.length };
}

// Each is almost something simpler, which the tracer must not mistake it for.
const OUTLINES: Record<string, Point[]> = {
  'a circle': ellipse(50, 50),
  'a circle, off by 1%': ellipse(50, 49.5),
  'an ellipse': ellipse(55, 30),
  'a circle that is a little square': squircle(2.1, 50),
  'a rounded square': squircle(4, 45),
  'a small rounded square': squircle(4, 6),
  'a circle drawn by hand': around((t) => 50 + 0.3 * Math.sin(5 * t + 1) + 0.2 * Math.cos(9 * t)),
  'an egg': around((t) => 48 + 3 * Math.cos(t)),
  '8 sides': regular(8, 50),
  '16 sides': regular(16, 50),
  '24 sides': regular(24, 50),
  'a square, off by 1 degree': [
    [30, 40],
    [130, 41.7],
    [130, 120],
    [31, 120],
  ],
  'a side with a slight bend': [
    [30, 40],
    [80, 37.8],
    [130, 40],
    [130, 120],
    [30, 120],
  ],
};

describe('the outline of a shape', () => {
  describe.each(Object.entries(OUTLINES))('with %s', (_, outline) => {
    it('stays within a fifth of a pixel', async () => {
      const { most, average } = await strayed(outline, pictureOf(outline));

      expect(most).toBeLessThan(0.2);
      expect(average).toBeLessThan(0.03);
    });

    it('stays within two fifths of a pixel after saving as a JPG', async () => {
      const { most, average } = await strayed(outline, await asJpg(pictureOf(outline), 85));

      expect(most).toBeLessThan(0.4);
      expect(average).toBeLessThan(0.07);
    });
  });

  it.each([2, 3, 5])('is exact, and the same each time, for squares of %i pixels', async (side) => {
    const places = [10, 47, 101];
    const squares = places.map((x) => `<rect x="${x}" y="20" width="${side}" height="${side}"/>`);
    const { svg } = await trace(draw(SIZE, SIZE, WHITE + squares.join('')));

    const found = readDoc(svg).first.shapes.filter(({ paint }) => paint.startsWith('#0'));
    expect(found.map(({ box }) => box).sort((a, b) => a[0] - b[0])).toEqual(
      places.map((x) => [x, 20, x + side, 20 + side]),
    );
  });
});
