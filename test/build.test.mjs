import assert from 'node:assert/strict';
import { readFile } from 'node:fs/promises';
import { dirname } from 'node:path';
import test from 'node:test';
import { fileURLToPath } from 'node:url';
import sharp from 'sharp';
import { openTracer, readPixels } from '../scripts/tracer.js';

const project = dirname(dirname(fileURLToPath(import.meta.url)));
const html = await readFile(`${project}/dist/index.html`, 'utf8');
const tracer = await openTracer(html);

test('the site is one self-contained page', () => {
  assert.match(html, /<title>[^<]*VectorRabbit<\/title>/);
  // The canonical link is an address, not something to download.
  assert.doesNotMatch(
    html.replace(/<link rel="canonical"[^>]*>/, ''),
    /<(?:script|img|link|image)\b[^>]+(?:src|href)=["']https?:\/\//i,
  );
  assert.doesNotMatch(html, /<!-- (?:styles|script|art|app|icon|engine) -->/);
});

test('the landing page is there before any script runs', () => {
  const beforeScripts = html.slice(0, html.lastIndexOf('<script>', html.indexOf('id="engine"')));
  assert.match(beforeScripts, /Pixels in\./);
  assert.match(beforeScripts, /Choose a picture/);
});

test('search engines can read what it does without running it', () => {
  assert.match(html, /<title>[^<]*image to SVG[^<]*<\/title>/);
  const body = html.slice(html.indexOf('<div id="app">'), html.indexOf('id="engine"'));
  assert.equal(body.match(/<h1\b/g).length, 1);
  assert.match(body, /<h3[^>]*>(?:<!--.*?-->)*Can I convert both PNG and JPG to SVG\?/);
  const about = JSON.parse(html.match(/<script type="application\/ld\+json">(.*?)<\/script>/s)[1]);
  assert.equal(about['@type'], 'WebApplication');
});

test('search engines and link previews get what they need', async () => {
  const meta = (name) =>
    new RegExp(`<meta\\s+(?:name|property)="${name}"\\s+content="([^"]+)"`).exec(html)?.[1];
  const address = /<link rel="canonical" href="([^"]+)"/.exec(html)[1];
  const about = JSON.parse(
    /<script type="application\/ld\+json">([\s\S]*?)<\/script>/.exec(html)[1],
  );

  assert.equal(meta('og:url'), address);
  assert.equal(about.url, address);
  assert.equal(about.offers.price, '0');
  for (const name of ['title', 'description', 'image']) {
    assert.ok(meta(`og:${name}`), name);
    assert.equal(meta(`twitter:${name}`), meta(`og:${name}`), name);
  }

  const manifest = JSON.parse(await readFile(`${project}/dist/site.webmanifest`, 'utf8'));
  const pictures = [
    meta('og:image').replace(address, ''),
    'apple-touch-icon.png',
    ...manifest.icons.map(({ src }) => src),
  ];
  for (const name of pictures) await readFile(`${project}/dist/${name}`);
});

test('each drawing is written once', () => {
  for (const name of ['face', 'pixels', 'rabbit', 'meadow', 'van', 'den-studio', 'toucan']) {
    assert.equal(html.split(`<symbol id="${name}"`).length, 2, name);
  }
});

test('every design token that is read is shipped', () => {
  const css = html.match(/<style>([\s\S]*?)<\/style>/)[1];
  for (const [, name] of css.matchAll(/var\((--[\da-z]+_)\)/g))
    assert.ok(css.includes(`${name}:`), name);
  assert.doesNotMatch(html, /--token-/);
});

// A red square on white.
const size = 48;
const redSquare = new Uint8Array(size * size * 4).fill(255);
for (let y = 12; y < 36; y++) {
  for (let x = 12; x < 36; x++) redSquare.set([220, 30, 30], (y * size + x) * 4);
}

const square = { pixels: redSquare, width: size, height: size };
const trace = ({ picture = square, ...settings } = {}) => tracer(picture, settings);
const fills = (svg) => [...svg.matchAll(/<path fill="([^"]+)"/g)].map((match) => match[1]).sort();

test('the tracer inside the page traces a picture', async () => {
  const { shapes, svg } = await trace();
  assert.equal(shapes, 2);
  assert.match(svg, /^<svg [\s\S]+<\/svg>\n$/);
});

test('a palette limits the colors, one group each', async () => {
  const palette = [
    [0, 0, 255, 255],
    [250, 240, 230, 255],
    [200, 60, 40, 255],
  ];
  const { shapes, svg } = await trace({ palette });
  assert.equal(shapes, 2);
  assert.deepEqual(fills(svg), ['#c83c28', '#faf0e6']);
  assert.equal(svg.match(/<g>/g).length, 2);
});

test('palette opacity fades a color or cuts it out', async () => {
  const palette = [
    [255, 255, 255, 0],
    [220, 30, 30, 128],
  ];
  const { shapes, svg } = await trace({ palette });
  assert.equal(shapes, 1);
  assert.deepEqual(fills(svg), ['#dc1e1e']);
  assert.match(svg, /fill-opacity="0.502"/);
});

test('saved labels give the same result as a full run', async () => {
  const palette = [
    [255, 255, 255, 255],
    [220, 30, 30, 255],
  ];
  const full = await trace({ palette });
  const reused = await trace({ palette, labels: full.labels });
  assert.equal(reused.svg, full.svg);
});

test('saving as a JPG does not add shapes', async () => {
  const drawing = sharp(`${project}/assets/art/toucan.svg`)
    .flatten({ background: '#fff' })
    .resize(640);
  const clean = await trace({ picture: await readPixels(drawing.clone()) });
  const jpg = await readPixels(sharp(await drawing.clone().jpeg({ quality: 80 }).toBuffer()));
  const [artwork, photo] = [
    await trace({ picture: jpg }),
    await trace({ picture: jpg, photo: true }),
  ];
  assert.ok(artwork.shapes >= 25, `only ${artwork.shapes} shapes`);
  assert.ok(artwork.shapes <= clean.shapes, `${artwork.shapes} shapes, not ${clean.shapes}`);
  assert.ok(photo.shapes > artwork.shapes);
});
