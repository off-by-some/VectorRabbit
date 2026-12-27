// Every drawing in assets/art becomes one <symbol>, written into the page once.
// Components show it with <Art name="rabbit" />, so art costs no JavaScript.
import { readdir, readFile } from 'node:fs/promises';
import { fileURLToPath } from 'node:url';

import { flattenColors } from './tokens.js';

const folder = new URL('../assets/art/', import.meta.url);
export const artFolder = fileURLToPath(folder);

const tight = (svg) =>
  svg
    .replace(/<!--[\s\S]*?-->/g, '')
    .replace(/>\s+</g, '><')
    .trim();

export const readArt = async (name) => tight(await readFile(new URL(name, folder), 'utf8'));

export async function artSprite() {
  const files = (await readdir(folder)).sort();
  const symbols = await Promise.all(
    files.map(async (file) => {
      const [name, type] = file.split('.');
      if (type === 'png') {
        const bytes = await readFile(new URL(file, folder));
        const [w, h] = [16, 20].map((at) => bytes.readUInt32BE(at));
        return `<symbol id="${name}" viewBox="0 0 ${w} ${h}"><image width="${w}" height="${h}" style="image-rendering:pixelated" href="data:image/png;base64,${bytes.toString('base64')}"/></symbol>`;
      }
      return (await readArt(file))
        .replace(/^<svg xmlns="[^"]*"/, `<symbol id="${name}"`)
        .replace(/<\/svg>$/, '</symbol>');
    }),
  );
  return `<svg width="0" height="0" style="position:absolute" aria-hidden="true">${symbols.join('')}</svg>`;
}

/** The tab icon: the face, standing on its own. */
export async function iconLink(css) {
  const face = (await readArt('face.svg')).replace(/ id="[^"]*"/g, '').replaceAll('"', "'");
  const flat = flattenColors(face, css)
    .replaceAll('#', '%23')
    .replaceAll('<', '%3C')
    .replaceAll('>', '%3E');
  return `<link rel="icon" href="data:image/svg+xml,${flat}" />`;
}
