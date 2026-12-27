import assert from 'node:assert/strict';
import { readdir, readFile } from 'node:fs/promises';
import { dirname, relative } from 'node:path';
import test from 'node:test';
import { fileURLToPath } from 'node:url';

// One token should be all it takes to change a color, a size or a breakpoint. These tests
// keep it that way: a value written straight into a component is one a theme can't reach.

const source = `${dirname(dirname(fileURLToPath(import.meta.url)))}/src/lib`;
const files = (await readdir(source, { recursive: true }))
  .filter((name) => /\.(svelte|scss)$/.test(name))
  .map((name) => `${source}/${name}`);

/** Every line of style in the components, with where it is. */
const lines = [];
for (const file of files) {
  const text = await readFile(file, 'utf8');
  const start = file.endsWith('.scss') ? 0 : text.search(/<style\b/);
  if (start < 0) continue;
  const before = text.slice(0, start).split('\n').length;
  text
    .slice(start)
    .split('\n')
    .forEach((line, i) => {
      const code = line.replace(/\/\/.*/, '').trim();
      if (code) lines.push({ code, at: `${relative(source, file)}:${before + i}` });
    });
}

const none = (broken, why) => {
  assert.deepEqual(
    lines.filter(({ code }) => broken(code)).map(({ code, at }) => `${at}  ${code}`),
    [],
    why,
  );
};

test('components take their colors from tokens', () => {
  none(
    (code) => /:.*(#[0-9a-f]{3,8}\b|\b(rgba?|hsla?|oklch)\()/i.test(code),
    'Add the color to styles/foundations and read its token.',
  );
});

test('screen sizes are known in one place', () => {
  none(
    (code) => /@media(?! \(hover: (hover|none)\))/.test(code),
    'Change a token in _responsive.scss, or use environments.when().',
  );
  none(
    (code) => /\d(s|d|l)?v(w|h|min|max|i|b)\b/.test(code),
    'Sizes that follow the window belong in the tokens.',
  );
});

test('everything scales with the page', () => {
  // Hairlines stay thin, and 16px is the least a field can be before iOS zooms in on it.
  none(
    (code) => [...code.matchAll(/([\d.]+)px/g)].some(([, size]) => size > 6 && size !== '16'),
    'Use rem, or a size token.',
  );
});

test('text uses the type scale', () => {
  none(
    (code) => /^font-size:/.test(code) && !/var\(--token-|\dem\b|inherit/.test(code),
    'Use one of the --token-theme-type sizes.',
  );
});
