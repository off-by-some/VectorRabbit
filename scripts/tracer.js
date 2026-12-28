// Runs the tracer that is inside a built page, for the tests.
import { inflateRawSync } from 'node:zlib';

export async function openTracer(html) {
  const packed = Buffer.from(html.match(/id="engine">([^<]+)</)[1], 'base64');
  const module = await WebAssembly.compile(inflateRawSync(packed));
  const imports = {};
  for (const { module: name, name: field } of WebAssembly.Module.imports(module)) {
    (imports[name] ??= {})[field] = () => 0;
  }

  return async ({ pixels, width, height }, { palette, labels, photo = false } = {}) => {
    const engine = (await WebAssembly.instantiate(module, imports)).exports;
    engine._initialize();

    const put = (pointer, bytes) => {
      new Uint8Array(engine.memory.buffer).set(bytes, pointer >>> 0);
    };
    put(engine.input_ptr(pixels.length), pixels);
    if (palette) put(engine.palette_ptr(palette.length), palette.flat());
    if (labels) put(engine.labels_ptr(labels.length / 4), labels);
    const shapes = engine.run(width, height, 1, 1e6, photo);
    const read = (pointer, length) =>
      new Uint8Array(engine.memory.buffer, pointer >>> 0, length).slice();
    return {
      shapes,
      svg: new TextDecoder().decode(read(engine.svg_ptr(), engine.svg_len())),
      labels: read(engine.labels(), engine.labels_len() * 4),
    };
  };
}

/** The pixels of a sharp image, as the tracer wants them. */
export async function readPixels(image) {
  const { data, info } = await image.ensureAlpha().raw().toBuffer({ resolveWithObject: true });
  return { pixels: data, width: info.width, height: info.height };
}
