// What `npm run build` promises about the finished site. `npm test` builds it first.
import { access, readFile } from 'node:fs/promises';
import { inflateRawSync } from 'node:zlib';
import { beforeAll, describe, expect, it } from 'vitest';
import { compileEngine } from './engine.js';

const dist = new URL('../dist/', import.meta.url);

let html;
beforeAll(async () => {
  html = await readFile(new URL('index.html', dist), 'utf8');
});
/** The landing page, as it is in the file: what comes before the app's own script. */
const landingPage = () => {
  const start = html.indexOf('<div id="app">');
  return html.slice(start, html.indexOf('<script>', start));
};
const address = () => /<link rel="canonical" href="([^"]+)"/.exec(html)[1];
const meta = (name) =>
  new RegExp(`<meta\\s+(?:name|property)="${name}"\\s+content="([^"]+)"`).exec(html)?.[1];

describe('the page', () => {
  it('is one file that downloads nothing else from the web', () => {
    // The canonical link is an address, not something to download.
    const loading = html.replace(/<link rel="canonical"[^>]*>/, '');

    expect(loading).not.toMatch(/<(?:script|img|link|image)\b[^>]+(?:src|href)=["']https?:\/\//i);
  });

  it('shows the landing page before any script runs', () => {
    expect(landingPage()).toContain('Pixels in.');
    expect(landingPage()).toContain('Choose a picture');
  });

  it('comes with every style value that its styles read', () => {
    // The build shortens the names of design tokens and leaves out those it finds unused.
    const css = /<style>([\s\S]*?)<\/style>/.exec(html)[1];
    const read = new Set([...css.matchAll(/var\((--[\da-z]+_)\)/g)].map(([, name]) => name));

    expect(read.size).toBeGreaterThan(0);
    expect([...read].filter((name) => !css.includes(`${name}:`))).toEqual([]);
  });

  it('carries the tracer', async () => {
    const packed = Buffer.from(/id="engine">([^<]+)</.exec(html)[1], 'base64');

    expect(inflateRawSync(packed).equals(await compileEngine())).toBe(true);
  });
});

describe('for search engines', () => {
  it('says in the title what it does', () => {
    expect(html).toMatch(/<title>[^<]*image to SVG[^<]*VectorRabbit<\/title>/);
  });

  it('has the questions and answers in the page itself', () => {
    expect(landingPage()).toMatch(
      /<h3[^>]*>(?:<!--.*?-->)*Can I convert both PNG and JPG to SVG\?/,
    );
  });

  it('describes a free web application at its own address', () => {
    const [, about] = /<script type="application\/ld\+json">([\s\S]*?)<\/script>/.exec(html);

    expect(JSON.parse(about)).toMatchObject({
      '@type': 'WebApplication',
      url: address(),
      offers: { price: '0' },
    });
  });
});

describe('for link previews', () => {
  it('links to its own address', () => {
    expect(meta('og:url')).toBe(address());
  });

  it.each(['title', 'description', 'image'])('has a %s, the same on every network', (part) => {
    expect(meta(`og:${part}`)).toBeTruthy();
    expect(meta(`twitter:${part}`)).toBe(meta(`og:${part}`));
  });
});

it('ships every picture that others ask for by address', async () => {
  const manifest = JSON.parse(await readFile(new URL('site.webmanifest', dist), 'utf8'));
  const pictures = [
    meta('og:image').replace(address(), ''),
    'apple-touch-icon.png',
    ...manifest.icons.map(({ src }) => src),
  ];

  await Promise.all(pictures.map((name) => access(new URL(name, dist))));
});
