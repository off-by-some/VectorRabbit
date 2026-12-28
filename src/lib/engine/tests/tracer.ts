// Runs the tracer without a page or a worker, for the tests beside this file.
import { compileEngine } from '../../../../scripts/engine.js';
import sharp, { type Sharp } from 'sharp';

type Color = [red: number, green: number, blue: number, alpha: number];

interface Settings {
  /** The only colors to use. */
  palette?: Color[];
  /** From an earlier result, to skip finding the shapes. */
  labels?: Uint8Array;
  photo?: boolean;
}

interface Exports {
  memory: WebAssembly.Memory;
  _initialize(): void;
  input_ptr(bytes: number): number;
  palette_ptr(colors: number): number;
  labels_ptr(count: number): number;
  run(width: number, height: number, detail: number, maxPixels: number, photo: boolean): number;
  svg_ptr(): number;
  svg_len(): number;
  labels(): number;
  labels_len(): number;
}

/** Pictures with fewer pixels than a quarter of this are enlarged, and larger ones shrunk. */
export const MAX_PIXELS = 1e6;

const engine = await WebAssembly.compile(Uint8Array.from(await compileEngine()));

/** A picture drawn from SVG code. Without a background, it is see-through. */
export const draw = (width: number, height: number, inside: string) =>
  sharp(
    Buffer.from(
      `<svg xmlns="http://www.w3.org/2000/svg" width="${width}" height="${height}">${inside}</svg>`,
    ),
  );

export const asJpg = async (picture: Sharp, quality: number) =>
  sharp(await picture.jpeg({ quality }).toBuffer());

/** Every call gets an engine of its own, as in the app. */
export async function trace(picture: Sharp, { palette, labels, photo = false }: Settings = {}) {
  const { data, info } = await picture.ensureAlpha().raw().toBuffer({ resolveWithObject: true });

  const imports: Record<string, Record<string, () => number>> = {};
  for (const { module, name } of WebAssembly.Module.imports(engine)) {
    (imports[module] ??= {})[name] = () => 0;
  }
  const instance = await WebAssembly.instantiate(engine, imports);
  const tracer = instance.exports as unknown as Exports;
  tracer._initialize();

  // Reserving room can move the memory, so the place comes first.
  const put = (at: number, bytes: ArrayLike<number>) => {
    new Uint8Array(tracer.memory.buffer).set(bytes, at >>> 0);
  };
  const take = (at: number, length: number) =>
    new Uint8Array(tracer.memory.buffer, at >>> 0, length).slice();

  put(tracer.input_ptr(data.length), data);
  if (palette) put(tracer.palette_ptr(palette.length), palette.flat());
  if (labels) put(tracer.labels_ptr(labels.length / 4), labels);
  const shapes = tracer.run(info.width, info.height, 1, MAX_PIXELS, photo);
  return {
    shapes,
    svg: new TextDecoder().decode(take(tracer.svg_ptr(), tracer.svg_len())),
    labels: take(tracer.labels(), tracer.labels_len() * 4),
  };
}
