// Draws the link preview and home screen icons in public/ from the site's own art.
// Run it after changing the rabbit, the brand colors or the words below:
//   npm run generate:social
// The preview is typeset by Chrome; set CHROME_PATH if it isn't in the usual place.
import { execFile } from 'node:child_process';
import { existsSync } from 'node:fs';
import { mkdtemp, readFile, rm, writeFile } from 'node:fs/promises';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';
import { promisify } from 'node:util';
import sharp from 'sharp';

import { readArt } from './art.js';
import { compileFoundations, flattenColors } from './tokens.js';

const out = (name) => fileURLToPath(new URL(`../public/${name}`, import.meta.url));
const css = await compileFoundations();
const color = (name) => flattenColors(`var(--token-theme-color-${name})`, css);
const face = flattenColors(await readArt('face.svg'), css);

// Icons: the face with room around it, since phones round the corners off.
for (const [name, size] of [
  ['apple-touch-icon.png', 180],
  ['icon-192.png', 192],
  ['icon-512.png', 512],
]) {
  const inner = Math.round(size * 0.72);
  const rabbit = await sharp(Buffer.from(face), { density: 300 })
    .resize(inner, inner, { fit: 'contain', background: '#0000' })
    .png()
    .toBuffer();
  await sharp({
    create: { width: size, height: size, channels: 4, background: color('surface-brand') },
  })
    .composite([{ input: rabbit }])
    .png({ palette: true })
    .toFile(out(name));
}

const chrome = [
  process.env.CHROME_PATH,
  '/Applications/Google Chrome.app/Contents/MacOS/Google Chrome',
  '/usr/bin/google-chrome',
  '/usr/bin/chromium',
].find((path) => path && existsSync(path));
if (!chrome) throw new Error('Chrome not found. Set CHROME_PATH to draw og.png.');

const font = await readFile(new URL('../assets/fonts/space-grotesk.woff2', import.meta.url));
const page = `<!doctype html><meta charset="utf-8"><style>
  @font-face { font-family: Grotesk; font-weight: 400 700; src: url(data:font/woff2;base64,${font.toString('base64')}); }
  * { box-sizing: border-box; margin: 0; }
  body { width: 1200px; height: 630px; padding: 0 72px; display: flex; align-items: center; justify-content: space-between;
    background: ${color('surface-brand')}; color: ${color('text-on-brand')}; font-family: Grotesk; }
  small { display: block; font-size: 34px; font-weight: 700; letter-spacing: -0.02em; }
  h1 { margin: 28px 0 32px; font-size: 96px; line-height: 0.98; letter-spacing: -0.045em; }
  p { font-size: 34px; font-weight: 500; line-height: 1.35; }
  svg { height: 490px; flex: none; }
</style><div><small>VectorRabbit</small><h1>Free image<br>to SVG<br>converter</h1><p>No account. No watermark.<br>Your picture stays on your device.</p></div>${face}`;

const folder = await mkdtemp(join(tmpdir(), 'vectorrabbit-'));
try {
  const file = join(folder, 'og.html');
  await writeFile(file, page);
  await promisify(execFile)(
    chrome,
    [
      '--headless',
      '--disable-gpu',
      '--hide-scrollbars',
      '--no-first-run',
      '--force-device-scale-factor=1',
      `--user-data-dir=${join(folder, 'profile')}`,
      '--window-size=1200,630',
      `--screenshot=${join(folder, 'og.png')}`,
      pathToFileURL(file).href,
    ],
    { timeout: 45_000 },
  );
  await sharp(join(folder, 'og.png')).png({ palette: true }).toFile(out('og.png'));
} finally {
  await rm(folder, { recursive: true, force: true, maxRetries: 5, retryDelay: 200 });
}
console.log('public/: og.png, apple-touch-icon.png, icon-192.png, icon-512.png');
