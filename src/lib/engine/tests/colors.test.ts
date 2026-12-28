import { readDoc } from '$lib/editing/edit.js';
import { describe, expect, it } from 'vitest';
import { draw, trace } from './tracer';

const redSquare = () =>
  draw(
    48,
    48,
    '<rect width="100%" height="100%" fill="#fff"/>' +
      '<rect x="12" y="12" width="24" height="24" fill="#dc1e1e"/>',
  );
const paints = (svg: string) => readDoc(svg).first.shapes.map(({ paint }) => paint);
const channels = (hex: string) => [1, 3, 5].map((at) => parseInt(hex.slice(at, at + 2), 16));

describe('tracing with a palette', () => {
  it('uses only its colors, and only those the picture needs', async () => {
    const { svg } = await trace(redSquare(), {
      palette: [
        [0, 0, 255, 255],
        [250, 240, 230, 255],
        [200, 60, 40, 255],
      ],
    });

    expect(paints(svg).sort()).toEqual(['#c83c28', '#faf0e6']);
  });

  it('puts the shapes of each color in a group', async () => {
    const { svg } = await trace(redSquare(), {
      palette: [
        [255, 255, 255, 255],
        [220, 30, 30, 255],
      ],
    });

    expect(svg.match(/<g>/g)).toHaveLength(2);
  });

  it('makes a color as see-through as the palette says', async () => {
    const { svg } = await trace(redSquare(), {
      palette: [
        [255, 255, 255, 255],
        [220, 30, 30, 128],
      ],
    });

    const red = readDoc(svg).first.shapes.find(({ paint }) => paint === '#dc1e1e')!;
    expect(red.alpha).toBeCloseTo(0.5, 2);
  });

  it('cuts out a color that the palette makes invisible', async () => {
    const { svg } = await trace(redSquare(), {
      palette: [
        [255, 255, 255, 0],
        [220, 30, 30, 255],
      ],
    });

    expect(paints(svg)).toEqual(['#dc1e1e']);
  });
});

describe('tracing a see-through picture', () => {
  const glass = '<circle cx="50" cy="80" r="35" fill="#457beb" fill-opacity="0.5"/>';
  const solid = '<rect x="100" y="40" width="40" height="60" fill="#e63946"/>';

  it('draws nothing where the picture is empty', async () => {
    expect((await trace(draw(160, 160, glass + solid))).shapes).toBe(2);
  });

  it('keeps the color and the opacity of glass', async () => {
    const { svg } = await trace(draw(160, 160, glass));

    const [circle] = readDoc(svg).first.shapes;
    expect(circle.alpha).toBe(0.5);
    channels(circle.paint).forEach((value, i) => {
      expect(Math.abs(value - channels('#457beb')[i])).toBeLessThanOrEqual(2);
    });
  });

  it('keeps solid shapes solid', async () => {
    const { svg } = await trace(draw(160, 160, glass + solid));

    expect(readDoc(svg).first.shapes).toContainEqual(
      expect.objectContaining({ paint: '#e63946', alpha: 1 }),
    );
  });

  it('keeps the color of a fade all the way, instead of mixing in a backdrop', async () => {
    const fade =
      '<linearGradient id="a"><stop stop-color="#dc1e5a"/>' +
      '<stop offset="1" stop-color="#dc1e5a" stop-opacity="0.2"/></linearGradient>';
    const { svg } = await trace(
      draw(
        160,
        160,
        `<defs>${fade}</defs><rect x="20" y="40" width="120" height="50" fill="url(#a)"/>`,
      ),
    );

    const stops = [...svg.matchAll(/stop-color="(#[^"]{6})"/g)].map(([, hex]) => channels(hex));
    expect(svg).toContain('stop-opacity');
    expect(stops).not.toHaveLength(0);
    for (const [red, green] of stops) {
      expect(red).toBeGreaterThan(205);
      expect(green).toBeLessThan(50);
    }
  });
});
