import sharp, { type Sharp } from 'sharp';
import { describe, expect, it } from 'vitest';
import { asJpg, draw, trace } from './tracer';

const [WIDTH, HEIGHT] = [320, 240];
const PAPER = '<rect width="100%" height="100%" fill="#fff"/>';
const picture = (inside: string) => draw(WIDTH, HEIGHT, PAPER + inside);

const stops = (colors: string[]) =>
  colors.map((c, i) => `<stop offset="${i / (colors.length - 1)}" stop-color="${c}"/>`).join('');
const straight = (...colors: string[]) =>
  `<linearGradient id="a" x2="1" y2="0">${stops(colors)}</linearGradient>`;
const round = (...colors: string[]) =>
  `<radialGradient id="a" cx=".4" cy=".4" r=".75">${stops(colors)}</radialGradient>`;
const box = (fill: string, x = 30, width = 260) =>
  `<rect x="${x}" y="40" width="${width}" height="160" fill="${fill}"/>`;

const found = (svg: string) =>
  [...svg.matchAll(/<(linear|radial)Gradient .*/g)].map(([row, kind]) => ({
    kind,
    colors: row.split('<stop').length - 1,
  }));

/** How far a drawing is from a picture, in color levels. */
async function distance(svg: string, original: Sharp) {
  const read = (image: Sharp) => image.flatten({ background: '#fff' }).raw().toBuffer();
  const [a, b] = await Promise.all([
    read(original.clone()),
    read(sharp(Buffer.from(svg)).resize(WIDTH, HEIGHT, { fit: 'fill' })),
  ]);
  return Math.sqrt(a.reduce((sum, v, i) => sum + (v - b[i]) ** 2, 0) / a.length);
}

describe('smooth shading becomes one shape with one gradient', () => {
  it.each([
    ['two colors', straight('#1f6feb', '#f5b942'), box('url(#a)'), 'linear', 2],
    [
      'a rainbow',
      straight('#e63946', '#f5b942', '#2a9d8f', '#1f6feb', '#8338ec'),
      box('url(#a)'),
      'linear',
      5,
    ],
    [
      'a ball',
      round('#fff', '#4a90d9', '#12305a'),
      '<circle cx="160" cy="120" r="90" fill="url(#a)"/>',
      'radial',
      3,
    ],
    [
      'an oval glow',
      round('#ffe9a8', '#c2410c'),
      '<ellipse cx="160" cy="120" rx="130" ry="70" fill="url(#a)"/>',
      'radial',
      2,
    ],
  ])('for %s', async (_, gradient, shape, kind, colors) => {
    const original = picture(`<defs>${gradient}</defs>${shape}`);
    const { svg, shapes } = await trace(original.clone());

    expect(shapes).toBe(2);
    expect(found(svg)).toEqual([{ kind, colors }]);
    expect(await distance(svg, original)).toBeLessThan(1.5);
  });

  it('for a shadow that fades out', async () => {
    const fade =
      '<radialGradient id="a"><stop stop-color="#234"/>' +
      '<stop offset="1" stop-color="#234" stop-opacity="0"/></radialGradient>';
    const shadow = draw(
      WIDTH,
      HEIGHT,
      `<defs>${fade}</defs><circle cx="160" cy="120" r="100" fill="url(#a)"/>`,
    );
    const { svg } = await trace(shadow.clone());

    expect(found(svg)[0]).toMatchObject({ kind: 'radial' });
    expect(await distance(svg, shadow)).toBeLessThan(2.5);
  });
});

// Whatever these look like, there is no gradient in them.
describe('flat colors stay flat', () => {
  const mix = (a: number[], b: number[], t: number) =>
    `rgb(${a.map((v, c) => Math.round(v + (b[c] - v) * t)).join()})`;
  const steps = (count: number, from: number[], to: number[]) =>
    Array.from({ length: count }, (_, i) =>
      box(mix(from, to, i / (count - 1)), 30 + (260 / count) * i, 260 / count + 1),
    ).join('');
  const target = Array.from({ length: 8 }, (_, i) => {
    const fill = mix([30, 60, 140], [240, 200, 120], i / 7);
    return `<circle cx="160" cy="120" r="${104 - 12 * i}" fill="${fill}"/>`;
  }).join('');

  describe.each([
    ['ten steps of color', steps(10, [31, 111, 235], [245, 185, 66])],
    ['six quiet steps', steps(6, [120, 140, 160], [170, 185, 200])],
    ['rings, like a target', target],
    ['shapes that touch', box('#e63946', 30, 130) + box('#f5b942', 160, 130)],
  ])('for %s', (_, shapes) => {
    it('in a clean picture', async () => {
      expect(found((await trace(picture(shapes))).svg)).toEqual([]);
    });

    it('in a JPG', async () => {
      expect(found((await trace(await asJpg(picture(shapes), 85))).svg)).toEqual([]);
    });
  });
});

it('keeps a soft shadow from coloring the shapes around it', async () => {
  const soft =
    '<filter id="b" x="-50%" y="-50%" width="200%" height="200%"><feGaussianBlur stdDeviation="9"/></filter>';
  const scene = draw(
    WIDTH,
    HEIGHT,
    `<defs>${straight('#457db3', '#d8c8a0')}${soft}</defs>` +
      '<rect width="320" height="130" fill="url(#a)"/>' +
      '<rect y="130" width="320" height="60" fill="#336670"/>' +
      '<rect y="190" width="320" height="50" fill="#244b55"/>' +
      '<rect x="80" y="112" width="160" height="50" rx="12" opacity=".4" filter="url(#b)"/>' +
      '<rect x="80" y="104" width="160" height="50" rx="12" fill="#1f211f"/>',
  );

  expect(await distance((await trace(scene.clone())).svg, scene)).toBeLessThan(4);
});

// Shading that is no gradient has to look as good as before. In a cone, colors turn around a
// center, so its pieces fit no single gradient, though many pairs of them nearly do.
it('leaves shading that is no gradient in pieces', async () => {
  const wedges = Array.from({ length: 180 }, (_, i) => {
    const [a, b] = [i, i + 1.2].map((turn) => (turn * Math.PI) / 90);
    const at = (angle: number) => `${160 + 100 * Math.cos(angle)} ${120 + 100 * Math.sin(angle)}`;
    return `<path d="M160 120L${at(a)}L${at(b)}z" fill="hsl(${i * 2} 70% 55%)"/>`;
  });
  const wheel = picture(wedges.join(''));

  expect(await distance((await trace(wheel.clone())).svg, wheel)).toBeLessThan(7);
});
