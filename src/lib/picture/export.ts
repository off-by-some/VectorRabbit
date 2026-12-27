import { isTouch } from '$lib/utils/platform';
import { renderVector, type Vector } from './vector';

export type Format = 'svg' | 'png' | 'jpg' | 'webp';

const MIME: Record<Format, string> = {
  svg: 'image/svg+xml',
  png: 'image/png',
  jpg: 'image/jpeg',
  webp: 'image/webp',
};

export const svgAt = ({ svg }: Vector, width: number, height: number) =>
  svg.replace(/ width="\d+" height="\d+"/, ` width="${width}" height="${height}"`);

/** The finished file. Throws a sentence worth showing when this device can't make it. */
export async function makeFile(vector: Vector, format: Format, width: number, height: number) {
  const type = MIME[format];
  if (format === 'svg') return new Blob([svgAt(vector, width, height)], { type });

  if (width > 16384 || height > 16384 || width * height > (isTouch ? 16.7e6 : 120e6)) {
    throw new Error('That’s too big for this device to draw. Pick a smaller size, or save an SVG.');
  }
  const canvas = renderVector(vector, width, height, format === 'jpg' ? '#fff' : '');
  const blob = await new Promise<Blob | null>((done) => {
    if (canvas) canvas.toBlob(done, type, 0.93);
    else done(null);
  });
  // Safari holds on to canvas memory otherwise.
  if (canvas) canvas.width = canvas.height = 1;

  if (!blob) {
    throw new Error('This device couldn’t draw that. Pick a smaller size, or save an SVG.');
  }
  if (blob.type !== type) {
    throw new Error('This browser can’t write WebP files. Pick PNG or JPG.');
  }
  return blob;
}

export function download(blob: Blob, name: string) {
  const link = document.createElement('a');
  link.href = URL.createObjectURL(blob);
  link.download = name;
  link.click();
  setTimeout(() => {
    URL.revokeObjectURL(link.href);
  }, 60_000);
}
