// Compiles src/lib/engine/engine.cpp to WebAssembly. Clang itself runs as WebAssembly
// from npm, so no system compiler is needed. The result is cached until the source changes.
import { createHash } from 'node:crypto';
import { mkdir, readFile, writeFile } from 'node:fs/promises';
import { deflateRawSync } from 'node:zlib';

export const engineSource = new URL('../src/lib/engine/engine.cpp', import.meta.url);
const cache = new URL('../node_modules/.cache/vectorrabbit/', import.meta.url);

const clang = [
  'clang++',
  '-std=c++20',
  // -O2 writes the same SVG as -O3, just as fast, in less code.
  '-O2',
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

export async function compileEngine() {
  const source = await readFile(engineSource);
  const key = createHash('sha256').update(source).update(clang.join()).digest('hex').slice(0, 16);
  const file = new URL(`engine-${key}.wasm`, cache);

  try {
    return await readFile(file);
  } catch {
    const { runClang } = await import('@yowasp/clang');
    const output = await runClang([...clang, 'engine.cpp', '-o', 'engine.wasm'], {
      'engine.cpp': source,
    });
    await mkdir(cache, { recursive: true });
    await writeFile(file, output['engine.wasm']);
    return Buffer.from(output['engine.wasm']);
  }
}

/** The bytes the page carries. src/lib/engine/load.ts unpacks them. */
export const packEngine = async () => deflateRawSync(await compileEngine(), { level: 9 });
