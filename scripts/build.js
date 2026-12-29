#!/usr/bin/env node
// Builds the whole site into one file: dist/index.html, beside a copy of public/
//
// The landing page is rendered ahead of time and comes first in the file, then the app,
// then the tracer. Browsers draw a page while it downloads, so the landing page never
// waits for the tracer behind it.
import { cp, mkdir, readFile, rm, writeFile } from 'node:fs/promises';
import { dirname, join } from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';
import { gzipSync } from 'node:zlib';
import { build } from 'vite';

import { artSprite, iconLink } from './art.js';
import { packEngine } from './engine.js';
import { slimTokens } from './tokens.js';

const project = dirname(dirname(fileURLToPath(import.meta.url)));
const outFile = join(project, 'dist/index.html');

const once = (source, marker, text) => {
  const parts = source.split(marker);
  if (parts.length !== 2) throw new Error(`index.html must contain exactly one ${marker}`);
  return parts.join(text);
};

async function client() {
  const [{ output }] = await build({
    root: project,
    logLevel: 'warn',
    build: {
      write: false,
      cssCodeSplit: false,
      assetsInlineLimit: Infinity,
      minify: 'terser',
      terserOptions: {
        ecma: 2020,
        toplevel: true,
        compress: { passes: 3, unsafe_arrows: true, unsafe_methods: true },
        format: { comments: false },
      },
      target: 'es2022',
      lib: { entry: 'src/main.ts', formats: ['iife'], name: 'vectorrabbit' },
    },
  });
  const text = (match) => output.find(({ fileName }) => match.test(fileName));
  return { js: text(/\.js$/).code, css: String(text(/\.css$/).source) };
}

async function landing() {
  const folder = join(project, 'node_modules/.cache/vectorrabbit/server');
  await build({
    root: project,
    logLevel: 'warn',
    ssr: { noExternal: true },
    build: { ssr: 'src/prerender.ts', outDir: folder, emptyOutDir: true, minify: false },
  });
  const { prerender } = await import(pathToFileURL(join(folder, 'prerender.js')).href);
  await rm(folder, { recursive: true });
  return prerender();
}

// One after the other: both compile the same components, and Sass is happier alone.
const app = await client();
const body = await landing();
const [sprite, icon, engine, template] = await Promise.all([
  artSprite(),
  iconLink(app.css),
  packEngine(),
  readFile(join(project, 'index.html'), 'utf8'),
]);

const { css, rename, kept, total } = slimTokens(app.css, app.js, body, sprite);
const js = rename(app.js).replaceAll('</script', '<\\/script');

let html = template.replace(/^\s*<script type="module"[^\n]*\n/m, '<!-- script -->');
html = html.replace(/>\s+</g, '><').replace(/\n\s+/g, ' ');
html = once(html, '<!-- icon -->', icon);
html = once(html, '<!-- styles -->', `<style>${css.trim()}</style>`);
html = once(html, '<!-- art -->', rename(sprite));
html = once(html, '<!-- app -->', rename(body));
const [top, bottom] = html.split('<!-- script -->');
const script = `<script>${js}</script>`;
const tracer = `<script type="text/plain" id="engine">${engine.toString('base64')}</script>`;
html = top + script + once(bottom, '<!-- engine -->', tracer);

await mkdir(dirname(outFile), { recursive: true });
await writeFile(outFile, html);
// What search engines, link previews and home screens ask for by address.
await cp(join(project, 'public'), dirname(outFile), { recursive: true });

const kb = (text) => gzipSync(text, { level: 9 }).length / 1000;
const sizes = { 'landing page': kb(top), app: kb(script), tracer: kb(tracer) };
for (const [part, size] of Object.entries(sizes)) {
  console.log(`  ${part.padEnd(13)} ${size.toFixed(1).padStart(6)} KB gzipped`);
}
console.log(
  `  whole file    ${kb(html).toFixed(1).padStart(6)} KB gzipped, ${(html.length / 1000).toFixed(0)} KB on disk`,
);
console.log(`  design tokens ${kept} of ${total} shipped`);
// For the badges in README.md. The tests add tests.json beside it.
await writeFile(
  join(dirname(outFile), 'size.json'),
  JSON.stringify({ gzipped: `${Math.round(kb(html))} KB` }),
);
console.log(`  ${outFile}`);
