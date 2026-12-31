// Measures the tracer against two ways to enlarge a picture, and writes the scores into the chart
// in assets/docs/benchmark.svg and its description in README.md. Needs ffmpeg:
//   npm run generate:benchmark
//
// Each picture is averaged down so that every small pixel is the mean of the block of large ones it
// replaces, enlarged again in three ways, and compared with the large one. The score is the mean
// CIEDE2000 color difference over all pixels. Another version of ffmpeg may score a little
// differently, so this is no part of the build.
import { execFile } from 'node:child_process';
import { mkdtemp, readFile, rm, writeFile } from 'node:fs/promises';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { fileURLToPath } from 'node:url';
import { promisify } from 'node:util';
import sharp from 'sharp';

import { compileEngine } from './engine.js';

const run = promisify(execFile);
const art = new URL('../assets/art/', import.meta.url);
// Chelsea, by Stéfan van der Walt (CC0), as it comes with scikit-image. Not in assets/art, because
// everything in there becomes a part of the page.
const photo = new URL('../assets/benchmark/chelsea.png', import.meta.url);
const chart = new URL('../assets/docs/benchmark.svg', import.meta.url);
const readme = new URL('../README.md', import.meta.url);

// The same numbers the app passes on for these settings; see src/lib/workspace/workspace.svelte.ts.
const DEFAULT = { detail: 1, maxPixels: 4e6, photo: false };
const FINEST_PHOTO = { detail: 2, maxPixels: 8e6, photo: true };

const drawing = (name) => async (width) =>
  draw(await readFile(new URL(`${name}.svg`, art), 'utf8'), width);
/** The part of the photograph that assets/docs/compare-photo.webp shows. It is never resized. */
const chelsea = () =>
  sharp(fileURLToPath(photo))
    .extract({ left: 36, top: 0, width: 400, height: 300 })
    .removeAlpha()
    .raw()
    .toBuffer({ resolveWithObject: true });

const TESTS = [
  {
    title: 'Flat illustrations',
    pictures: [drawing('rocket'), drawing('toucan'), drawing('cupcake')],
    width: 240,
    times: 6,
    settings: DEFAULT,
  },
  {
    title: 'Shaded illustration',
    pictures: [drawing('sailboat')],
    width: 320,
    times: 4,
    settings: DEFAULT,
  },
  {
    title: 'Shaded illustration',
    pictures: [drawing('sailboat')],
    width: 240,
    times: 6,
    settings: DEFAULT,
  },
  { title: 'Photograph', pictures: [chelsea], width: 200, times: 2, settings: FINEST_PHOTO },
];

/** Draws an SVG this wide, straight from its curves. */
const draw = (svg, width) => {
  const own = Number(/viewBox="0 0 ([\d.]+)/.exec(svg)[1]);
  return sharp(Buffer.from(svg), { density: (72 * width) / own })
    .resize(width)
    .removeAlpha()
    .raw()
    .toBuffer({ resolveWithObject: true });
};

function shrink({ data, info }, times) {
  const [width, height] = [info.width / times, info.height / times];
  const small = Buffer.alloc(width * height * 3);
  for (let i = 0; i < small.length; i++) {
    const pixel = Math.floor(i / 3);
    const [x, y] = [(pixel % width) * times, Math.floor(pixel / width) * times];
    let sum = 0;
    for (let v = 0; v < times; v++) {
      for (let u = 0; u < times; u++) sum += data[((y + v) * info.width + x + u) * 3 + (i % 3)];
    }
    small[i] = Math.round(sum / times ** 2);
  }
  return sharp(small, { raw: { width, height, channels: 3 } });
}

const engine = await WebAssembly.compile(await compileEngine());

async function trace(picture, { detail, maxPixels, photo }) {
  const { data, info } = await picture
    .clone()
    .ensureAlpha()
    .raw()
    .toBuffer({ resolveWithObject: true });
  // The engine reports progress and asks for a few system calls. Neither matters here.
  const imports = {};
  for (const { module, name } of WebAssembly.Module.imports(engine)) {
    (imports[module] ??= {})[name] = () => 0;
  }
  const { exports } = await WebAssembly.instantiate(engine, imports);
  exports._initialize();
  const at = exports.input_ptr(data.length);
  new Uint8Array(exports.memory.buffer).set(data, at);
  exports.run(info.width, info.height, detail, maxPixels, photo);
  const svg = new Uint8Array(exports.memory.buffer, exports.svg_ptr(), exports.svg_len());
  return new TextDecoder().decode(svg);
}

async function enlarge(folder, picture, filter) {
  const [from, to] = [join(folder, 'small.png'), join(folder, 'large.png')];
  await picture.clone().png().toFile(from);
  await run('ffmpeg', ['-v', 'error', '-y', '-i', from, '-vf', filter, '-frames:v', '1', to]);
  return sharp(to).removeAlpha().raw().toBuffer();
}

const lanczos = (times) =>
  `format=gbrp,scale=iw*${times}:ih*${times}:flags=lanczos+accurate_rnd,format=rgb24`;
/** The filter goes from 2x to 4x, and Lanczos does the rest. */
const xbr = (times) =>
  times > 4
    ? `xbr=4,scale=iw*${times}/4:-1:flags=lanczos,format=rgb24`
    : `xbr=${times},format=rgb24`;

const linear = Array.from({ length: 256 }, (_, i) =>
  i / 255 > 0.04045 ? ((i / 255 + 0.055) / 1.055) ** 2.4 : i / 255 / 12.92,
);
const bend = (t) => (t > 0.008856 ? Math.cbrt(t) : 7.787 * t + 16 / 116);

function toLab(r, g, b) {
  const [R, G, B] = [linear[r], linear[g], linear[b]];
  const x = bend((0.412453 * R + 0.35758 * G + 0.180423 * B) / 0.95047);
  const y = bend(0.212671 * R + 0.71516 * G + 0.072169 * B);
  const z = bend((0.019334 * R + 0.119193 * G + 0.950227 * B) / 1.08883);
  return [116 * y - 16, 500 * (x - y), 200 * (y - z)];
}

const turn = 2 * Math.PI;
const cos = (degrees) => Math.cos((degrees * Math.PI) / 180);
const angle = (b, a) => (Math.atan2(b, a) + turn) % turn;

/** CIEDE2000, as in Sharma, Wu and Dalal (2005). */
function difference([l1, a1, b1], [l2, a2, b2]) {
  const mean7 = ((Math.hypot(a1, b1) + Math.hypot(a2, b2)) / 2) ** 7;
  const stretch = 1.5 - 0.5 * Math.sqrt(mean7 / (mean7 + 25 ** 7));
  const [c1, c2] = [Math.hypot(a1 * stretch, b1), Math.hypot(a2 * stretch, b2)];
  const [h1, h2] = [angle(b1, a1 * stretch), angle(b2, a2 * stretch)];
  const gray = c1 * c2 === 0;

  let dh = gray ? 0 : h2 - h1;
  if (dh > Math.PI) dh -= turn;
  if (dh < -Math.PI) dh += turn;
  let h = h1 + h2;
  if (!gray) h = (Math.abs(h1 - h2) > Math.PI ? h + (h < turn ? turn : -turn) : h) / 2;
  h *= 180 / Math.PI;

  const l = (l1 + l2) / 2;
  const c = (c1 + c2) / 2;
  const t =
    1 - 0.17 * cos(h - 30) + 0.24 * cos(2 * h) + 0.32 * cos(3 * h + 6) - 0.2 * cos(4 * h - 63);
  const twist = 60 * Math.exp(-(((h - 275) / 25) ** 2));
  const pull = -2 * Math.sqrt(c ** 7 / (c ** 7 + 25 ** 7)) * Math.sin((twist * Math.PI) / 180);
  const L = (l2 - l1) / (1 + (0.015 * (l - 50) ** 2) / Math.sqrt(20 + (l - 50) ** 2));
  const C = (c2 - c1) / (1 + 0.045 * c);
  const H = (2 * Math.sqrt(c1 * c2) * Math.sin(dh / 2)) / (1 + 0.015 * c * t);
  return Math.sqrt(Math.max(0, L * L + C * C + H * H + pull * C * H));
}

function score(a, b) {
  if (a.length !== b.length) throw new Error('The pictures differ in size');
  let sum = 0;
  for (let i = 0; i < a.length; i += 3) {
    if (a[i] === b[i] && a[i + 1] === b[i + 1] && a[i + 2] === b[i + 2]) continue;
    sum += difference(toLab(a[i], a[i + 1], a[i + 2]), toLab(b[i], b[i + 1], b[i + 2]));
  }
  return sum / (a.length / 3);
}

async function measure({ pictures, width, times, settings }, folder) {
  const totals = { VectorRabbit: 0, Lanczos: 0, xBR: 0 };
  for (const picture of pictures) {
    const original = await picture(width * times);
    const small = shrink(original, times);
    const traced = await draw(await trace(small, settings), width * times);
    totals.VectorRabbit += score(original.data, traced.data);
    totals.Lanczos += score(original.data, await enlarge(folder, small, lanczos(times)));
    totals.xBR += score(original.data, await enlarge(folder, small, xbr(times)));
  }
  return Object.entries(totals).map(([method, sum]) => ({
    method,
    // Rounded first, so that the chart shows a tie where its numbers do.
    score: Number((sum / pictures.length).toFixed(2)),
  }));
}

const INK = '#20282d';
const QUIET = '#495960';
const RULE = '#dfe5e6';
const BARS = { VectorRabbit: '#ef6659', Lanczos: INK, xBR: '#ebb046' };

const text = (x, y, size, words, { color = QUIET, bold = false, anchor = 'start' } = {}) =>
  `<text x="${x}" y="${y}" text-anchor="${anchor}" font-size="${size}" font-weight="${bold ? 700 : 400}" fill="${color}">${words}</text>`;
const box = (x, y, width, height, color, round = 0) =>
  `<rect x="${x}" y="${y}" width="${width}" height="${height}" rx="${round}" fill="${color}"/>`;

function drawChart(results) {
  const [left, right, zero, top, rowHeight, barHeight] = [32, 888, 366, 162, 110, 27];
  const most = Math.max(1, ...results.flatMap(({ scores }) => scores.map(({ score }) => score)));
  const last = Math.ceil(most);
  const unit = 480 / last;
  const end = top + rowHeight * results.length - 12;
  const strong = { color: INK, bold: true };
  const note = (y, name, words) => [text(left, y, 17, name, strong), text(174, y, 17, words)];

  const axis = Array.from({ length: last + 1 }, (_, i) => [
    box(zero + i * unit, top, 1, end - top, RULE),
    text(zero + i * unit, 148, 16, i, { bold: true, anchor: 'middle' }),
  ]);
  const rows = results.map(({ title, width, times, scores }, i) => {
    const y = top + rowHeight * i;
    const best = Math.min(...scores.map(({ score }) => score));
    return [
      i ? box(left, y - 9, right - left, 1, RULE) : [],
      text(left, y + 48, 20, title, strong),
      text(left, y + 73, 17, `${width} → ${width * times} px  (${times}×)`),
      scores.map(({ method, score }, k) => {
        const line = y + 33 + barHeight * k;
        const length = score * unit;
        const look = score === best ? strong : {};
        return [
          text(344, line, 17, method, { ...look, anchor: 'end' }),
          box(zero, line - 14, length.toFixed(1), 16, BARS[method], 3),
          // Keeps the lines of the axis out of the number.
          box((zero + length + 5).toFixed(1), line - 17, 52, 22, 'white'),
          text((zero + length + 10).toFixed(1), line, 19, score.toFixed(2), look),
        ];
      }),
    ];
  });

  return [
    `<svg xmlns="http://www.w3.org/2000/svg" width="920" height="${end + 240}" viewBox="0 0 920 ${end + 240}" role="img" aria-labelledby="title desc" font-family="Arial, Liberation Sans, sans-serif">`,
    '<title id="title">VectorRabbit benchmark results</title>',
    '<desc id="desc">Mean CIEDE2000 color difference. Shorter bars indicate closer matches to the original. Values in each group are ordered VectorRabbit, Lanczos, xBR. The lowest is bold.</desc>',
    box(0, 0, 920, end + 240, '#fff'),
    text(30, 55, 38, 'Benchmark results', strong),
    text(
      left,
      89,
      20,
      'Mean CIEDE2000 color difference. Lower scores mean a closer match to the original.',
    ),
    box(left, 119, right - left, 2, INK),
    text(left, 148, 14, 'IMAGE', { bold: true }),
    text(344, 148, 14, 'METHOD', { bold: true, anchor: 'end' }),
    axis,
    rows,
    box(0, end + 21, 920, 219, '#f4f6f6'),
    text(left, end + 58, 21, 'How we measured', strong),
    text(
      left,
      end + 86,
      18,
      'We downsampled each image, enlarged it again and compared it with the original.',
    ),
    note(
      end + 123,
      'Illustrations',
      'Default tracing settings. The flat illustration scores average three images.',
    ),
    note(
      end + 152,
      'Photograph',
      'Photo mode, maximum detail and Best quality on a 200 × 150 px input.',
    ),
    note(
      end + 181,
      'xBR',
      'For enlargements above 4×, we applied Lanczos after FFmpeg’s edge-preserving filter.',
    ),
    text(left, end + 217, 16, 'Photograph “Chelsea” by Stéfan van der Walt (CC0).'),
    '</svg>\n',
  ]
    .flat(Infinity)
    .join('\n');
}

/** The chart in words, for those who can't see it. */
const describe = (results) =>
  [
    'Bar chart of mean CIEDE2000 color difference, where lower is closer to the original.',
    ...results.map(({ title, times, scores }) => {
      const list = scores.map(({ method, score }) => `${method} ${score.toFixed(2)}`).join(', ');
      return `${title}, ${times}×: ${list}.`;
    }),
  ].join(' ');

const folder = await mkdtemp(join(tmpdir(), 'benchmark-'));
const results = [];
try {
  for (const test of TESTS) results.push({ ...test, scores: await measure(test, folder) });
} finally {
  await rm(folder, { recursive: true });
}

const page = await readFile(readme, 'utf8');
const description = /(?<=<img src="assets\/docs\/benchmark\.svg" alt=")[^"]*/;
if (!description.test(page)) throw new Error('README.md does not show the chart');
await writeFile(chart, drawChart(results));
await writeFile(readme, page.replace(description, describe(results)));

for (const { title, width, times, scores } of results) {
  const list = scores.map(({ method, score }) => `${method} ${score.toFixed(2)}`).join('   ');
  console.log(`  ${`${title}, ${width} px, ${times}x`.padEnd(34)} ${list}`);
}
