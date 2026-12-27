// Draws assets/art/meadow-pixels.png from meadow.svg, in the default theme's colors.
// Run it after changing the scenery or the brand colors:
//   npm run generate:meadow
import { fileURLToPath } from 'node:url';
import sharp from 'sharp';

import { artFolder, readArt } from './art.js';
import { compileFoundations, flattenColors } from './tokens.js';

const PIXEL = 16; // One big square, in the drawing's own units.
const GROUND = 0.88; // Where the ground starts, as in MeadowWalk.svelte.

const css = await compileFoundations();
const svg = await readArt('meadow.svg');
const [, width, height] = /viewBox="0 0 (\d+) (\d+)"/.exec(svg).map(Number);
const backdrop = flattenColors(
  `<rect width="${width}" height="${height}" fill="var(--token-theme-color-surface-brand)"/><rect y="${height * GROUND}" width="${width}" height="${height}" fill="var(--token-theme-color-art-ink)"/>`,
  css,
);
const scene = flattenColors(svg, css)
  .replace(/(<svg [^>]*)>/, `$1 width="${width}" height="${height}">`)
  .replace('</defs>', `</defs>${backdrop}`);

const target = fileURLToPath(new URL('meadow-pixels.png', `file://${artFolder}`));
const { size } = await sharp(await sharp(Buffer.from(scene)).png().toBuffer())
  .resize(Math.round(width / PIXEL), Math.round(height / PIXEL), { fit: 'fill', kernel: 'linear' })
  .png({ palette: true, colours: 64, dither: 0 })
  .toFile(target);
console.log(`meadow-pixels.png: ${(size / 1000).toFixed(1)} KB`);
