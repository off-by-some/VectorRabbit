// Runs the tracer away from the page, so the page stays responsive.
import type { TraceJob, TraceNews } from './trace';

interface Engine {
  memory: WebAssembly.Memory;
  _initialize?: () => void;
  input_ptr(bytes: number): number;
  palette_ptr(colors: number): number;
  labels_ptr(count: number): number;
  run(width: number, height: number, detail: number, maxPixels: number, photo: boolean): number;
  svg_ptr(): number;
  svg_len(): number;
  labels(): number;
  labels_len(): number;
}

const tell = (news: TraceNews, transfer: Transferable[] = []) => {
  postMessage(news, { transfer });
};

onmessage = async ({ data: job }: MessageEvent<TraceJob>) => {
  try {
    const imports: Record<string, Record<string, WebAssembly.ImportValue>> = {};
    for (const { module, name } of WebAssembly.Module.imports(job.module)) {
      (imports[module] ??= {})[name] = () => 0;
    }
    imports.env.progress = (stage: number, part: number) => {
      tell({ stage, part });
    };

    const instance = await WebAssembly.instantiate(job.module, imports);
    const engine = instance.exports as unknown as Engine;
    engine._initialize?.();

    // Reserving room can move the engine's memory, so ask for the place first.
    const put = (at: number, bytes: Uint8Array | Uint8ClampedArray) => {
      new Uint8Array(engine.memory.buffer).set(bytes, at >>> 0);
    };
    const take = (at: number, length: number) =>
      new Uint8Array(engine.memory.buffer, at >>> 0, length).slice();

    put(engine.input_ptr(job.pixels.length), job.pixels);
    if (job.palette) put(engine.palette_ptr(job.palette.length / 4), job.palette);
    if (job.labels) put(engine.labels_ptr(job.labels.length / 4), job.labels);
    engine.run(job.width, job.height, job.detail, job.maxPixels, job.photo);

    const svg = new TextDecoder().decode(take(engine.svg_ptr(), engine.svg_len()));
    const labels = job.labels ? null : take(engine.labels(), engine.labels_len() * 4);
    tell({ svg, labels }, labels ? [labels.buffer] : []);
  } catch (error) {
    tell({ error: String(error) });
  }
};
