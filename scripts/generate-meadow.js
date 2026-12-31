// Draws the pixel versions of the meadow and its clouds, in the default theme's colors.
// Run it after changing the scenery or the brand colors:
//   npm run generate:meadow
import { fileURLToPath } from 'node:url';
import sharp from 'sharp';

import { artFolder, readArt } from './art.js';
import { compileFoundations, flattenColors } from './tokens.js';

const PIXEL = 16; // One big square, in the drawing's own units.

const css = await compileFoundations();
const [width, height] = [1648, 400];

/**
 * Each big square is the mean of what it covers and nothing beside it, so that whatever keeps to
 * the grid stays crisp.
 */
async function draw(name) {
  const svg = (await readArt(`${name}.svg`))
    .replace(/(<svg [^>]*)>/, `$1 width="${width}" height="${height}">`)
    // How plants move. Here they stand still.
    .replace(/ style="(rotate|translate):[^"]*"/g, '');
  const { data } = await sharp(Buffer.from(flattenColors(svg, css)))
    .ensureAlpha()
    .raw()
    .toBuffer({ resolveWithObject: true });

  const [across, down] = [width / PIXEL, height / PIXEL];
  const squares = Buffer.alloc(across * down * 4);
  for (let square = 0; square < across * down; square++) {
    const [left, top] = [(square % across) * PIXEL, Math.floor(square / across) * PIXEL];
    const sums = [0, 0, 0, 0];
    for (let v = 0; v < PIXEL; v++) {
      for (let u = 0; u < PIXEL; u++) {
        const at = ((top + v) * width + left + u) * 4;
        const alpha = data[at + 3];
        for (let c = 0; c < 3; c++) sums[c] += data[at + c] * alpha;
        sums[3] += alpha;
      }
    }
    for (let c = 0; c < 3; c++) squares[square * 4 + c] = Math.round(sums[c] / (sums[3] || 1));
    squares[square * 4 + 3] = Math.round(sums[3] / PIXEL ** 2);
  }
  const { size } = await sharp(squares, { raw: { width: across, height: down, channels: 4 } })
    .png({ palette: true, colours: 64, dither: 0 })
    .toFile(fileURLToPath(new URL(`${name}-pixels.png`, `file://${artFolder}`)));
  console.log(`${name}-pixels.png: ${(size / 1000).toFixed(1)} KB`);
}

await draw('meadow');
await draw('meadow-clouds');
