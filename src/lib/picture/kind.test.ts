import sharp, { type Sharp } from 'sharp';
import { describe, expect, it } from 'vitest';
import { guessKind } from './kind';

const guess = async (picture: Sharp) => {
  const { data, info } = await picture.ensureAlpha().raw().toBuffer({ resolveWithObject: true });
  return guessKind({ data: new Uint8ClampedArray(data), width: info.width, height: info.height });
};

/** The same numbers every time, from 0 up to `below`. */
const noise = () => {
  let seed = 1;
  return (below: number) => (seed = (seed * 16807) % 2147483647) % below;
};

describe('guessing what a picture is', () => {
  describe.each(['toucan', 'rocket', 'cupcake'])('for the drawing of a %s', (name) => {
    const drawing = () => sharp(`assets/art/${name}.svg`).flatten({ background: '#fff' });

    it('says artwork', async () => {
      expect(await guess(drawing())).toBe('artwork');
    });

    it.each([90, 60, 30])('says artwork after saving as a JPG of quality %i', async (quality) => {
      expect(await guess(sharp(await drawing().jpeg({ quality }).toBuffer()))).toBe('artwork');
    });

    it('says artwork when it has grain too faint to see', async () => {
      const { data, info } = await drawing()
        .resize(1200)
        .removeAlpha()
        .raw()
        .toBuffer({ resolveWithObject: true });
      const random = noise();
      const grainy = Uint8ClampedArray.from(data, (value) => value + random(3) - 1);
      const { width, height } = info;

      expect(await guess(sharp(grainy, { raw: { width, height, channels: 3 } }))).toBe('artwork');
    });
  });

  describe('for a photo', () => {
    // Soft light with a little grain, as a camera would see it.
    const photo = (width: number, height: number, contrast = 1) => {
      const random = noise();
      const data = Uint8ClampedArray.from({ length: width * height * 3 }, (_, i) => {
        const pixel = Math.floor(i / 3);
        const [x, y] = [pixel % width, Math.floor(pixel / width)];
        const light = 70 * Math.sin(x / 60 + (i % 3)) + 40 * Math.cos(y / 45);
        return 110 + contrast * light + random(9);
      });
      return sharp(data, { raw: { width, height, channels: 3 } });
    };

    it('says photo', async () => {
      expect(await guess(photo(600, 400))).toBe('photo');
    });

    it('says photo when it is so soft that only the grain gives it away', async () => {
      expect(await guess(photo(600, 400, 0.2))).toBe('photo');
    });

    it('says photo when it sits on a plain white backdrop', async () => {
      const input = await photo(400, 300).png().toBuffer();
      const backdrop = sharp({
        create: { width: 900, height: 700, channels: 3, background: '#fff' },
      });

      const picture = await backdrop.composite([{ input }]).png().toBuffer();
      expect(await guess(sharp(picture))).toBe('photo');
    });
  });

  it.each([
    [1, 1],
    [10, 400],
  ])('has an answer for an empty picture of %i by %i', (width, height) => {
    const data = new Uint8ClampedArray(width * height * 4);

    expect(['artwork', 'photo']).toContain(guessKind({ data, width, height }));
  });
});
