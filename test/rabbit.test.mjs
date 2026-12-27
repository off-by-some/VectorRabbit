import assert from 'node:assert/strict';
import { dirname } from 'node:path';
import test from 'node:test';
import { fileURLToPath, pathToFileURL } from 'node:url';
import { build } from 'vite';

// The rabbit on the landing page groups by the editor's rules, and the file it saves has to
// look like the one on screen.
const project = dirname(dirname(fileURLToPath(import.meta.url)));
const outDir = `${project}/node_modules/.cache/vectorrabbit/test`;
await build({
  root: project,
  configFile: false,
  logLevel: 'warn',
  build: {
    ssr: true,
    outDir,
    rollupOptions: { input: ['folders', 'rabbit'].map((name) => `src/lib/landing/${name}.ts`) },
  },
});
const load = (name) => import(pathToFileURL(`${outDir}/${name}.js`).href);
const { countShapes, inside, join, merged, part, present, writeRabbit } = await load('folders');
const { COATS, dress, EVERY_PIECE } = await load('rabbit');

const FACE = ['head', 'blaze', 'muzzle', 'mouth'];
const start = { units: [{ name: 'Ears', kids: ['ear-left', 'ear-right'] }, ...FACE], chosen: FACE };
const look = dress(COATS[0]);

test('two presses of Group put the rabbit back together', () => {
  const once = join(start);
  assert.equal(once.made, 'Face');
  assert.equal(once.chosen.length, 6);
  const twice = join(once);
  assert.equal(twice.made, 'Rabbit');
  assert.deepEqual(
    twice.units[0].kids.map(({ name }) => name),
    ['Ears', 'Face'],
  );
  assert.equal(join(twice), twice, 'one whole group has nothing to join');
});

test('one color in a group is one shape', () => {
  const [ears] = start.units;
  assert.deepEqual(
    merged(ears, look).map(({ count }) => count),
    [2, 2],
  );
  assert.equal(countShapes(join(join(start)).units[0], look), 5);
  assert.equal(countShapes({ name: 'All', kids: EVERY_PIECE }, look), 3);
});

test('Ungroup opens one level at a time', () => {
  const whole = join(join(start));
  const once = part(whole);
  assert.deepEqual(
    once.units.map(({ name }) => name),
    ['Ears', 'Face'],
  );
  assert.equal(part(once).units.length, 6);
});

test('a single group takes in loose pieces, and removed pieces leave it', () => {
  const { units } = join({ units: start.units, chosen: ['ear-left', 'ear-right', 'head'] });
  assert.deepEqual(inside(units.at(-1)), ['ear-left', 'ear-right', 'head']);
  assert.deepEqual(present(units, ['ear-left', 'ear-right', 'head']), ['blaze', 'muzzle', 'mouth']);
});

const save = (units, colors) => writeRabbit(units, colors, (key) => `[${key}]`);

test('the saved file has a <g> for every group and one path for every color', () => {
  for (const coat of COATS) {
    const svg = save(join(join(start)).units, dress(coat));
    assert.match(svg, /<g id="Rabbit"><g id="Ears">.*<\/g><g id="Face">.*<\/g><\/g>/, coat.label);
  }
  const svg = save(join(join(start)).units, look);
  assert.match(svg, /<path d="\[ear-left\]\[ear-right\]"/);
  assert.match(svg, /<path d="\[muzzle\]\[eyes\]"/);
});

test('a group that would hide something is written piece by piece', () => {
  const { units } = join({ units: [...EVERY_PIECE], chosen: ['head', 'mouth'] });
  const svg = save(units, look);
  const at = (key) => svg.indexOf(`[${key}]`);
  assert.ok(at('head') < at('blaze') && at('blaze') < at('muzzle') && at('muzzle') < at('smile'));
});
