// Cuts Space Grotesk down to the characters the interface uses. Run it after a font update:
//   npm run generate:font
// Anything outside this set (a project named in Japanese, say) falls back to the system font.
import { readFile, writeFile } from 'node:fs/promises';
import subsetFont from 'subset-font';

const ASCII = Array.from({ length: 95 }, (_, i) => String.fromCharCode(32 + i)).join('');
const source = new URL(
  '../node_modules/@fontsource-variable/space-grotesk/files/space-grotesk-latin-wght-normal.woff2',
  import.meta.url,
);
const target = new URL('../assets/fonts/space-grotesk.woff2', import.meta.url);

const font = await subsetFont(await readFile(source), `${ASCII}×’‘“”…–—·éèüöäñç`, {
  targetFormat: 'woff2',
  variationAxes: { wght: { min: 400, max: 700 } },
});
await writeFile(target, font);
console.log(`space-grotesk.woff2: ${(font.length / 1000).toFixed(1)} KB`);
