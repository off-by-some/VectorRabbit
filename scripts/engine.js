// Compiles src/lib/engine/engine.cpp, and the tracer it calls, to WebAssembly. Clang itself runs
// as WebAssembly from npm, so no system compiler is needed. The result is cached until the source
// changes.
import { createHash } from 'node:crypto';
import { mkdir, readdir, readFile, writeFile } from 'node:fs/promises';
import { deflateRawSync } from 'node:zlib';

const engineFolder = new URL('../src/lib/engine/', import.meta.url);
const cache = new URL('../node_modules/.cache/vectorrabbit/', import.meta.url);

const clang = [
  'clang++',
  '-std=c++20',
  // Modules of the tracer include each other by name, as in picture/picture.hpp.
  '-Itracer',
  // -O2 writes the same SVG as -O3, just as fast, in less code.
  '-O2',
  // Without this, loops come out larger but no faster.
  '-fno-unroll-loops',
  '-flto',
  '-msimd128',
  '-ffast-math',
  '-fno-exceptions',
  '-fno-rtti',
  '-mexec-model=reactor',
  '-ffunction-sections',
  '-Wl,--gc-sections',
  '-Wl,--strip-all',
];

/** The C++ files in a folder, and nothing else, as the nested objects Clang takes for folders. */
async function readSources(folder) {
  const entries = await readdir(folder, { withFileTypes: true });
  const sources = await Promise.all(
    entries
      .filter((entry) => entry.isDirectory() || /\.[ch]pp$/.test(entry.name))
      .sort((a, b) => (a.name < b.name ? -1 : 1))
      .map(async (entry) => [
        entry.name,
        entry.isDirectory()
          ? await readSources(new URL(`${entry.name}/`, folder))
          : await readFile(new URL(entry.name, folder), 'utf8'),
      ]),
  );
  return Object.fromEntries(sources.filter(([, content]) => Object.keys(content).length));
}

/** The paths of all files to compile. Headers come along with the files that include them. */
const compiledFiles = (sources, folder = '') =>
  Object.entries(sources).flatMap(([name, content]) => {
    if (typeof content !== 'string') return compiledFiles(content, `${folder}${name}/`);
    return name.endsWith('.cpp') ? [folder + name] : [];
  });

export async function compileEngine() {
  const sources = await readSources(engineFolder);
  const key = createHash('sha256')
    .update(JSON.stringify([clang, sources]))
    .digest('hex')
    .slice(0, 16);
  const file = new URL(`engine-${key}.wasm`, cache);

  try {
    return await readFile(file);
  } catch {
    const { runClang } = await import('@yowasp/clang');
    const output = await runClang(
      [...clang, ...compiledFiles(sources), '-o', 'engine.wasm'],
      sources,
    );
    await mkdir(cache, { recursive: true });
    await writeFile(file, output['engine.wasm']);
    return Buffer.from(output['engine.wasm']);
  }
}

/** The bytes the page carries. src/lib/engine/load.ts unpacks them. */
export const packEngine = async () => deflateRawSync(await compileEngine(), { level: 9 });
