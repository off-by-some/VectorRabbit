import sharp, { type Sharp } from 'sharp';
import { describe, expect, it } from 'vitest';
import { draw, trace } from './tracer';

const [WIDTH, HEIGHT] = [160, 120];

/** Random numbers that are the same every time: mean 0, spread 1. */
function random(seed: number) {
  let state = seed;
  const next = () => (state = (state * 48271) % 2147483647) / 2147483647;
  return () => Math.sqrt(-2 * Math.log(next())) * Math.cos(2 * Math.PI * next());
}

/** One color with grain, and nothing in it to find. */
function grain(seed: number, loud: number, width = WIDTH, height = HEIGHT) {
  const normal = random(seed);
  const channels = 3;
  const pixels = Uint8ClampedArray.from(
    { length: width * height * channels },
    (_, i) => [120, 150, 90][i % channels] + loud * normal(),
  );
  return sharp(pixels, { raw: { width, height, channels } }).png();
}

/** A drawing seen through grain. */
async function grainy(picture: Sharp, loud: number) {
  const { data, info } = await picture.removeAlpha().raw().toBuffer({ resolveWithObject: true });
  const normal = random(7);
  const pixels = Uint8ClampedArray.from(data, (value) => value + loud * normal());
  const { width, height, channels } = info;
  return sharp(pixels, { raw: { width, height, channels } }).png();
}

const again = async (picture: Sharp) => sharp(await picture.toBuffer());
const seeds = Array.from({ length: 12 }, (_, i) => i + 1);

describe('grain', () => {
  it.each([4, 8, 16])('is no shape, when it moves colors by %i', async (loud) => {
    for (const seed of seeds) expect((await trace(grain(seed, loud))).shapes).toBe(1);
  });

  it('is no shape after the picture was enlarged, which makes blotches of it', async () => {
    for (const seed of seeds) {
      const small = await again(grain(seed, 12, WIDTH / 2, HEIGHT / 2));

      expect((await trace(small.resize(WIDTH, HEIGHT, { kernel: 'cubic' }))).shapes).toBe(1);
    }
  });

  it('is no shape after a blur', async () => {
    for (const seed of seeds) {
      expect((await trace((await again(grain(seed, 16))).blur(0.7))).shapes).toBe(1);
    }
  });

  it('hides nothing that stands out from it, dark or light', async () => {
    const shapes = ['#20282d', '#c8d8e0', '#8a6a40', '#5a8a50']
      .map((fill, i) => `<circle cx="${30 + 34 * i}" cy="60" r="13" fill="${fill}"/>`)
      .join('');
    const picture = draw(
      WIDTH,
      HEIGHT,
      `<rect width="100%" height="100%" fill="#78965a"/>${shapes}`,
    );

    expect((await trace(await grainy(picture, 6))).shapes).toBe(5);
  });

  it('leaves the details of a drawing', async () => {
    const cupcake = sharp('assets/art/cupcake.svg').flatten({ background: '#fff' }).resize(320);
    const clean = (await trace(cupcake.clone())).shapes;

    expect((await trace(await grainy(cupcake, 4))).shapes).toBeGreaterThan(clean / 2);
  });
});
