import { svelte } from '@sveltejs/vite-plugin-svelte';
import path from 'node:path';
import type { Plugin } from 'vite';
import { defineConfig } from 'vitest/config';

import { artFolder, artSprite, iconLink } from './scripts/art.js';
import { packEngine } from './scripts/engine.js';
import { compileFoundations } from './scripts/tokens.js';

/** What scripts/build.js writes into the page, served live while developing. */
function pageParts(): Plugin {
  return {
    name: 'page-parts',
    apply: 'serve',
    transformIndexHtml: async (html) =>
      html
        .replace('<!-- art -->', await artSprite())
        .replace('<!-- icon -->', await iconLink(await compileFoundations())),
    configureServer(server) {
      server.watcher.add(artFolder);
      server.watcher.on('change', (file) => {
        if (file.startsWith(artFolder)) server.ws.send({ type: 'full-reload' });
      });
      server.middlewares.use('/engine', (_request, response, next) => {
        packEngine().then((bytes) => response.end(bytes), next);
      });
    },
  };
}

export default defineConfig({
  plugins: [svelte(), pageParts()],
  publicDir: 'public',
  resolve: {
    alias: {
      $lib: path.resolve('./src/lib'),
      styles: path.resolve('./src/styles'),
    },
  },
  test: {
    // Next to what they test.
    include: ['{src,scripts}/**/*.test.{ts,js}'],
    // The count goes on the site, for a badge in README.md.
    reporters: ['default', ['json', { outputFile: 'dist/tests.json' }]],
    // Some trace a whole picture, and CI is slower than a laptop.
    testTimeout: 60_000,
    hookTimeout: 60_000,
  },
});
