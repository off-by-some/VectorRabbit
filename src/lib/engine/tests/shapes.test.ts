import { readDoc } from '$lib/editing/edit.js';
import sharp from 'sharp';
import { beforeAll, describe, expect, it } from 'vitest';
import { asJpg, draw, MAX_PIXELS, trace } from './tracer';

const WHITE = '<rect width="100%" height="100%" fill="#fff"/>';
const drawing = (name: string, width: number) =>
  sharp(`assets/art/${name}.svg`).flatten({ background: '#fff' }).resize(width);

describe('finding the shapes in a picture', () => {
  it('finds one for each area of color', async () => {
    const picture = draw(48, 48, `${WHITE}<rect x="12" y="12" width="24" height="24"/>`);

    expect((await trace(picture)).shapes).toBe(2);
  });

  describe('when a color drifts within a shape', () => {
    const halves = (left: string, right: string) =>
      draw(
        700,
        500,
        `${WHITE}<rect x="100" y="100" width="250" height="300" fill="${left}"/>` +
          `<rect x="350" y="100" width="250" height="300" fill="${right}"/>`,
      );

    it('keeps the shape whole if nobody can see the difference', async () => {
      expect((await trace(halves('#4ab959', '#4bb85b'))).shapes).toBe(2);
    });

    it('splits it if the difference shows', async () => {
      expect((await trace(halves('#4ab959', '#4aad59'))).shapes).toBe(3);
    });

    it('splits it in a photo, where faint shades matter', async () => {
      expect((await trace(halves('#4ab959', '#4bb85b'), { photo: true })).shapes).toBe(3);
    });
  });

  describe('with details of a pixel or two', () => {
    // Large enough not to be enlarged, which would blur single pixels away.
    const dotsFound = async (side: number, fill: string) => {
      const dots = Array.from(
        { length: 10 },
        (_, i) =>
          `<rect x="${50 + 20 * i}" y="50" width="${side}" height="${side}" fill="${fill}"/>`,
      );
      const night = draw(700, 500, `<rect width="100%" height="100%"/>${dots.join('')}`);
      return (await trace(night)).shapes - 1;
    };

    it('leaves out faint single pixels, which leak through where shapes meet', async () => {
      expect(await dotsFound(1, '#404040')).toBe(0);
    });

    it('keeps bright single pixels', async () => {
      expect(await dotsFound(1, '#fff')).toBe(10);
    });

    it('keeps faint dots that are larger', async () => {
      expect(await dotsFound(2, '#404040')).toBe(10);
    });
  });

  // Wobbly outlines are made of many short pieces: these took nearly twice as many.
  it.each([
    ['rocket', 900],
    ['toucan', 850],
    ['cupcake', 950],
    ['sailboat', 600],
  ])('draws the %s in long lines and curves', async (name, most) => {
    const { svg } = await trace(drawing(name, 480));

    let pieces = 0;
    for (const [, command, numbers] of svg.matchAll(/([lc])([-\d. ]+)/g)) {
      pieces += numbers.match(/-?[\d.]+/g)!.length / (command === 'l' ? 2 : 6);
    }
    expect(pieces).toBeLessThan(most);
  });

  it('leaves next to no crumbs in a large clean drawing', async () => {
    const { svg } = await trace(drawing('rabbit', 750));

    const crumbs = readDoc(svg).first.shapes.filter(({ area }) => area < 4);
    expect(crumbs.length).toBeLessThan(15);
  });

  describe('when a drawing was saved as a JPG', () => {
    let clean: number;
    let artwork: number;
    let photo: number;
    beforeAll(async () => {
      const count = async (...given: Parameters<typeof trace>) => (await trace(...given)).shapes;
      clean = await count(drawing('toucan', 640));
      artwork = await count(await asJpg(drawing('toucan', 640), 80));
      photo = await count(await asJpg(drawing('toucan', 640), 80), { photo: true });
    });

    it('does not turn the smudges into shapes', () => {
      expect(artwork).toBeLessThanOrEqual(clean);
    });

    it('still finds the shapes of the drawing', () => {
      expect(artwork).toBeGreaterThanOrEqual(25);
    });

    it('keeps more of the texture if it is said to be a photo', () => {
      expect(photo).toBeGreaterThan(artwork);
    });
  });
});

describe('the size of the result', () => {
  const [width, height] = [1501, 1003];
  const box = [300, 200, 900, 700];

  describe('when the picture is too large to work with', () => {
    let svg: string;
    beforeAll(async () => {
      expect(width * height).toBeGreaterThan(MAX_PIXELS);
      const [left, top, right, bottom] = box;
      const square = `<rect x="${left}" y="${top}" width="${right - left}" height="${bottom - top}"/>`;
      ({ svg } = await trace(draw(width, height, WHITE + square)));
    });

    it('is the size of the picture', () => {
      expect(svg).toMatch(new RegExp(`^<svg [^>]* width="${width}" height="${height}"`));
    });

    it('has the shapes where they were in the picture', () => {
      const [, drawnWidth, drawnHeight] = /viewBox="0 0 (\d+) (\d+)"/.exec(svg)!.map(Number);
      const square = readDoc(svg).first.shapes.find(({ paint }) => paint.startsWith('#0'))!;

      square.box.forEach((at, side) => {
        const scale = side % 2 ? height / drawnHeight : width / drawnWidth;
        expect(Math.abs(at * scale - box[side])).toBeLessThan(0.5);
      });
    });
  });
});

describe('labels from an earlier trace', () => {
  const picture = () =>
    draw(48, 48, `${WHITE}<rect x="12" y="12" width="24" height="24" fill="#dc1e1e"/>`);

  it('give the same result as finding the shapes again', async () => {
    const first = await trace(picture());

    expect((await trace(picture(), { labels: first.labels })).svg).toBe(first.svg);
  });

  it('are ignored when they belong to a picture of another size', async () => {
    const { labels } = await trace(draw(20, 20, WHITE));

    expect((await trace(picture(), { labels })).svg).toBe((await trace(picture())).svg);
  });
});
