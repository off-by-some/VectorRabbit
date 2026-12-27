import { fileURLToPath } from 'node:url';

const DEFINITION = /(--token-[\w-]+):([^;}]*)/g;
const MENTION = /--token-[\w-]+/g;

/**
 * Design tokens are written generously and shipped sparingly: any token that nothing reads
 * is dropped, and the rest get short names. Reading a token that doesn't exist is an error.
 */
export function slimTokens(css, ...others) {
  // A token has one value per environment or theme that changes it.
  const defined = new Map();
  for (const [, name, value] of css.matchAll(DEFINITION)) {
    defined.set(name, [...(defined.get(name) ?? []), value]);
  }

  const used = new Set();
  const read = (text) => {
    for (const [name] of text.matchAll(MENTION)) {
      if (used.has(name)) continue;
      if (!defined.has(name)) throw new Error(`Unknown design token: ${name}`);
      used.add(name);
      defined.get(name).forEach(read);
    }
  };
  read(css.replace(DEFINITION, ''));
  others.forEach(read);

  const short = new Map([...used].map((name, i) => [name, `--${i.toString(36)}_`]));
  const rename = (text) => text.replace(MENTION, (name) => short.get(name) ?? name);
  const slim = css
    .replace(/(--token-[\w-]+):[^;}]*;?/g, (rule, name) => (used.has(name) ? rule : ''))
    .replace(/[^{}]+\{\}/g, '');
  return { css: rename(slim), rename, kept: used.size, total: defined.size };
}

/** Writes a drawing's tokens out as plain colors, for places without the page's CSS. */
export function flattenColors(svg, css) {
  const values = new Map();
  for (const [, name, value] of css.matchAll(DEFINITION)) {
    if (!values.has(name)) values.set(name, value.trim()); // The first is the default theme.
  }
  let flat = svg;
  while (/var\(/.test(flat)) {
    flat = flat
      .replace(/var\((--token-[\w-]+)\)/g, (_, name) => values.get(name))
      .replace(/var\(--(?!token)[\w-]+,\s*([^()]+)\)/g, '$1');
  }
  return flat;
}

/** The compiled foundations, for scripts that run without a build. */
export async function compileFoundations() {
  const { compile } = await import('sass');
  const folder = fileURLToPath(new URL('../src/styles', import.meta.url));
  return compile(`${folder}/foundations/index.scss`, { loadPaths: [folder] }).css;
}
