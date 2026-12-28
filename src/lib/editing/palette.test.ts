import { describe, expect, it } from 'vitest';
import { fromHex, missingColor, readHex, sampleColors, suggestPalettes } from './palette.js';

/** A picture of upright stripes, 20 pixels each. */
function striped(colors: string[]) {
  const [width, height] = [colors.length * 20, 40];
  const data = new Uint8ClampedArray(width * height * 4);
  for (let i = 0; i < width * height; i++) {
    data.set([...fromHex(colors[Math.floor((i % width) / 20)]), 255], i * 4);
  }
  return { data, width, height };
}
const empty = { data: new Uint8ClampedArray(400), width: 10, height: 10 };

const COLORS = ['#1b4d89', '#ed553b', '#f2b134', '#ffffff'];

describe('reading a color code', () => {
  it.each([
    ['F80', '#ff8800'],
    [' f80 ', '#ff8800'],
    ['#1B4D89', '#1b4d89'],
  ])('understands "%s"', (text, hex) => {
    expect(readHex(text)).toBe(hex);
  });

  it.each(['', '#12', 'red', '#1234567'])('refuses "%s"', (text) => {
    expect(readHex(text)).toBeNull();
  });
});

describe('suggesting palettes for a picture', () => {
  it('offers every size, from two colors to all there are', () => {
    const palettes = suggestPalettes(sampleColors(striped(COLORS)));

    expect(palettes.map((palette) => palette.length)).toEqual([2, 3, 4]);
  });

  it.each([[COLORS], [['#000000', '#00ff00', '#123456']]])(
    'gives the exact colors of the picture: %s',
    (colors) => {
      const largest = suggestPalettes(sampleColors(striped(colors))).at(-1)!;

      expect(largest.sort()).toEqual([...colors].sort());
    },
  );

  it.each([
    ['is empty', empty],
    ['has a single color', striped(['#ffffff'])],
  ])('offers none when the picture %s', (_, picture) => {
    expect(suggestPalettes(sampleColors(picture))).toEqual([]);
  });
});

describe('adding a color to a palette', () => {
  it('offers the color of the picture that is missing', () => {
    const samples = sampleColors(striped(COLORS));

    expect(missingColor(samples, ['#1b4d89', '#f2b134', '#ffffff'])).toBe('#ed553b');
  });

  it('offers gray when the picture is empty', () => {
    expect(missingColor(sampleColors(empty), ['#000000'])).toBe('#808080');
  });
});
