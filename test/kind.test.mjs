import assert from 'node:assert/strict';
import { readFile } from 'node:fs/promises';
import { dirname } from 'node:path';
import test from 'node:test';
import { fileURLToPath, pathToFileURL } from 'node:url';
import sharp from 'sharp';
import { build } from 'vite';

const project = dirname(dirname(fileURLToPath(import.meta.url)));
const outDir = `${project}/node_modules/.cache/vectorrabbit/test-kind`;
await build({
  root: project,
  configFile: false,
  logLevel: 'warn',
  resolve: { alias: { $lib: `${project}/src/lib` } },
  build: { ssr: true, outDir, rollupOptions: { input: `${project}/src/lib/picture/kind.ts` } },
});
const { guessKind } = await import(pathToFileURL(`${outDir}/kind.js`));

const guess = async (picture) => {
  const { data, info } = await picture.ensureAlpha().raw().toBuffer({ resolveWithObject: true });
  return guessKind({ data, width: info.width, height: info.height });
};
const drawing = async (name) =>
  sharp(await readFile(`${project}/assets/art/${name}.svg`)).flatten({ background: '#fff' });
// Soft light with a little grain, as a camera would see it.
const camera = (width, height) => {
  const data = Buffer.alloc(width * height * 3);
  let seed = 1;
  for (let i = 0; i < data.length; i++) {
    seed = (seed * 16807) % 2147483647;
    const pixel = Math.floor(i / 3);
    const [x, y] = [pixel % width, Math.floor(pixel / width)];
    data[i] = 110 + 70 * Math.sin(x / 60 + (i % 3)) + 40 * Math.cos(y / 45) + (seed % 9);
  }
  return sharp(data, { raw: { width, height, channels: 3 } });
};

test('drawings are artwork, also after saving as a JPG', async () => {
  for (const name of ['toucan', 'rocket', 'cupcake']) {
    assert.equal(await guess((await drawing(name)).clone()), 'artwork', name);
    for (const quality of [90, 60, 30]) {
      const jpg = await (await drawing(name)).jpeg({ quality }).toBuffer();
      assert.equal(await guess(sharp(jpg)), 'artwork', `${name} at ${quality}`);
    }
  }
});

test('photos are photos, also on a plain white backdrop', async () => {
  assert.equal(await guess(camera(600, 400)), 'photo');
  const input = await camera(400, 300).png().toBuffer();
  const white = { width: 900, height: 700, channels: 3, background: '#fff' };
  const onWhite = await sharp({ create: white }).composite([{ input }]).png().toBuffer();
  assert.equal(await guess(sharp(onWhite)), 'photo');
});

test('tiny and empty pictures get an answer', async () => {
  for (const [width, height] of [
    [1, 1],
    [10, 400],
  ]) {
    const picture = { data: new Uint8ClampedArray(width * height * 4), width, height };
    assert.ok(['artwork', 'photo'].includes(guessKind(picture)));
  }
});
