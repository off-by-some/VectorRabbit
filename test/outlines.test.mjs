import assert from 'node:assert/strict';
import { readFile } from 'node:fs/promises';
import { dirname } from 'node:path';
import test from 'node:test';
import { fileURLToPath } from 'node:url';
import sharp from 'sharp';
import { openTracer, readPixels } from '../scripts/tracer.js';
import { readDoc } from '../src/lib/editing/edit.js';

const project = dirname(dirname(fileURLToPath(import.meta.url)));
const page = `${project}/dist/index.html`;
const trace = await openTracer(await readFile(page, 'utf8'));

const SIZE = 160;
const CENTER = SIZE / 2;
const TURN = 2 * Math.PI;
const draw = (inside) =>
  sharp(
    Buffer.from(
      `<svg xmlns="http://www.w3.org/2000/svg" width="${SIZE}" height="${SIZE}">${inside}</svg>`,
    ),
  );
const onWhite = (points) =>
  draw(
    `<rect width="100%" height="100%" fill="#fff"/><path d="M${points.join('L')}Z" fill="#26394f"/>`,
  );

// Outlines as many points, from their distance to the middle.
const around = (radius) =>
  Array.from({ length: 1440 }, (_, i) => {
    const angle = (TURN * i) / 1440;
    const r = radius(angle);
    return [CENTER + r * Math.cos(angle), CENTER + r * Math.sin(angle)];
  });
const ellipse = (a, b) => around((t) => (a * b) / Math.hypot(b * Math.cos(t), a * Math.sin(t)));
const squircle = (n, a) =>
  around((t) => a / (Math.abs(Math.cos(t)) ** n + Math.abs(Math.sin(t)) ** n) ** (1 / n));
const regular = (n, r) =>
  Array.from({ length: n }, (_, i) => [
    CENTER + r * Math.cos(0.3 + (TURN * i) / n),
    CENTER + r * Math.sin(0.3 + (TURN * i) / n),
  ]);

/** From a point to the nearest side. */
const distance = (points, px, py) =>
  Math.min(
    ...points.map(([x, y], i) => {
      const [u, v] = points[(i + 1) % points.length];
      const [dx, dy] = [u - x, v - y];
      const t = Math.min(Math.max(((px - x) * dx + (py - y) * dy) / (dx * dx + dy * dy), 0), 1);
      return Math.hypot(x + dx * t - px, y + dy * t - py);
    }),
  );

/** How far the traced outline strays from the true one, in pixels: at worst and on average. */
async function stray(points, image) {
  const { svg } = await trace(await readPixels(image));
  const doc = readDoc(svg);
  const shape = doc.first.shapes.find(({ paint }) => /^#2/.test(paint));
  const scale = SIZE / Number(/viewBox="0 0 (\d+)/.exec(svg)[1]);
  const far = shape.loops.flat().flatMap((n) => {
    const c = doc.curves[Math.abs(n) - 1];
    return Array.from({ length: 12 }, (_, i) => {
      const t = i / 12;
      const u = 1 - t;
      const at = (k) =>
        ((u ** 3 * c[k] + 3 * t * u * u * c[k + 2] + 3 * t * t * u * c[k + 4] + t ** 3 * c[k + 6]) *
          scale) /
        100;
      return distance(points, at(0), at(1));
    });
  });
  return [Math.max(...far), far.reduce((a, b) => a + b) / far.length];
}

const ALMOST = {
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

for (const [name, points] of Object.entries(ALMOST)) {
  test(`${name} stays what it is`, async () => {
    const [worst, average] = await stray(points, onWhite(points));
    assert.ok(worst < 0.2 && average < 0.03, `off by ${worst.toFixed(3)}, ${average.toFixed(3)}`);
    const jpg = await onWhite(points).jpeg({ quality: 85 }).toBuffer();
    const [most, usual] = await stray(points, sharp(jpg));
    assert.ok(most < 0.4 && usual < 0.07, `JPG off by ${most.toFixed(3)}, ${usual.toFixed(3)}`);
  });
}

test('small squares come out exact, and equal', async () => {
  for (const side of [2, 3, 5]) {
    const squares = [10, 47, 101].map(
      (x) => `<rect x="${x}" y="20" width="${side}" height="${side}"/>`,
    );
    const { svg } = await trace(
      await readPixels(draw(`<rect width="100%" height="100%" fill="#fff"/>${squares.join('')}`)),
    );
    const { first } = readDoc(svg);
    const found = first.shapes.filter(({ paint }) => /^#0/.test(paint));
    assert.deepEqual(
      found.map(({ box }) => box).sort((a, b) => a[0] - b[0]),
      [10, 47, 101].map((x) => [x, 20, x + side, 20 + side]),
    );
  }
});

test('see-through colors keep their color and their opacity', async () => {
  const glass = '<circle cx="50" cy="80" r="35" fill="#457beb" fill-opacity="0.5"/>';
  const solid = '<rect x="100" y="40" width="40" height="60" fill="#e63946"/>';
  const { shapes, svg } = await trace(await readPixels(draw(glass + solid)));
  assert.equal(shapes, 2);
  const [circle] = readDoc(svg).first.shapes.filter(({ alpha }) => alpha < 1);
  assert.equal(circle.alpha, 0.5);
  const channel = (hex, i) => parseInt(hex.slice(i, i + 2), 16);
  for (const i of [1, 3, 5]) {
    assert.ok(Math.abs(channel(circle.paint, i) - channel('#457beb', i)) <= 2, circle.paint);
  }
  assert.match(svg, /fill="#e63946" d="[^"]+"\/>/);
});

test('a fade to nothing keeps its color all the way', async () => {
  const fade =
    '<linearGradient id="a"><stop stop-color="#dc1e5a"/>' +
    '<stop offset="1" stop-color="#dc1e5a" stop-opacity="0.2"/></linearGradient>';
  const { svg } = await trace(
    await readPixels(
      draw(`<defs>${fade}</defs><rect x="20" y="40" width="120" height="50" fill="url(#a)"/>`),
    ),
  );
  assert.match(svg, /stop-opacity/);
  for (const [, red, green] of svg.matchAll(/stop-color="#(..)(..)../g)) {
    assert.ok(parseInt(red, 16) > 205 && parseInt(green, 16) < 50, `#${red}${green}..`);
  }
});
