import { loadEngine } from './load';
import TraceWorker from './worker?worker&inline';

export interface TraceJob {
  module: WebAssembly.Module;
  pixels: Uint8ClampedArray;
  width: number;
  height: number;
  detail: number;
  maxPixels: number;
  /** Photos keep their texture; in artwork, faint smudges beside edges are cleaned away. */
  photo: boolean;
  /** RGBA bytes, or null to keep every shade. */
  palette: Uint8Array | null;
  /** The shapes an earlier run found, so a new palette starts from them. */
  labels: Uint8Array | null;
}

export type TraceNews =
  { stage: number; part: number } | { svg: string; labels: Uint8Array | null } | { error: string };

// What each engine stage is called, and the slice of the bar it fills.
const STAGES: [label: string, from: number, to: number][] = [
  ['Getting ready…', 0, 0.02],
  ['Finding the shapes…', 0.02, 0.4],
  ['Drawing the curves…', 0.4, 0.5],
  ['Checking every edge…', 0.5, 1],
  ['Matching the colors…', 0.38, 0.4],
];

/** Traces a picture. Abort the signal to stop at once. */
export async function trace(
  job: Omit<TraceJob, 'module'>,
  signal: AbortSignal,
  onprogress: (label: string, part: number) => void,
): Promise<{ svg: string; labels: Uint8Array | null }> {
  const module = await loadEngine();
  signal.throwIfAborted();

  const worker = new TraceWorker();
  try {
    return await new Promise((resolve, reject) => {
      signal.addEventListener('abort', () => {
        reject(signal.reason as Error);
      });
      worker.onerror = () => {
        reject(new Error('The tracer stopped'));
      };
      worker.onmessage = ({ data }: MessageEvent<TraceNews>) => {
        if ('error' in data) reject(new Error(data.error));
        else if ('svg' in data) resolve(data);
        else {
          const [label, from, to] = STAGES[data.stage];
          onprogress(label, from + (to - from) * data.part);
        }
      };
      worker.postMessage({ ...job, module }, [job.pixels.buffer]);
    });
  } finally {
    worker.terminate();
  }
}
