import {
  sampleColors,
  suggestPalettes,
  toHex,
  type Sample,
  type Triple,
} from '$lib/editing/palette.js';
import type { Kind } from '$lib/projects/types';
import { guessKind } from './kind';

/** The picture someone gave us, decoded. */
export interface Picture {
  canvas: HTMLCanvasElement;
  /** Its true size; the canvas is smaller for very large pictures. */
  width: number;
  height: number;
  opaque: boolean;
  colors: Sample[];
  /** Suggested palettes, from the fewest colors to the most. */
  palettes: string[][];
  /** What it looks like, going by its pixels. */
  kind: Kind;
}

const MOST_PIXELS = 8e6;

export function makeCanvas(width: number, height: number) {
  const canvas = document.createElement('canvas');
  canvas.width = Math.max(1, Math.round(width));
  canvas.height = Math.max(1, Math.round(height));
  return canvas;
}

async function decode(blob: Blob): Promise<ImageBitmap | HTMLImageElement> {
  try {
    return await createImageBitmap(blob);
  } catch {
    // SVG files, and a few formats only <img> understands.
    const image = new Image();
    const url = URL.createObjectURL(blob);
    try {
      image.src = url;
      await image.decode();
      return image;
    } finally {
      URL.revokeObjectURL(url);
    }
  }
}

export async function readPicture(blob: Blob): Promise<Picture> {
  const image = await decode(blob);
  const { width, height } = image;
  if (!width || !height) throw new Error('This picture has no size');

  const scale = Math.min(1, Math.sqrt(MOST_PIXELS / (width * height)));
  const canvas = makeCanvas(width * scale, height * scale);
  const context = canvas.getContext('2d', { willReadFrequently: true })!;
  context.imageSmoothingQuality = 'high';
  context.drawImage(image, 0, 0, canvas.width, canvas.height);
  if ('close' in image) image.close();

  const pixels = context.getImageData(0, 0, canvas.width, canvas.height);
  let opaque = true;
  for (let i = 3; i < pixels.data.length && opaque; i += 4) opaque = pixels.data[i] === 255;

  const colors = sampleColors(pixels);
  const palettes = suggestPalettes(colors);
  return { canvas, width, height, opaque, colors, palettes, kind: guessKind(pixels) };
}

/** The color a picture's top edge mostly has, for a project cover that blends into it. */
export function edgeColor(canvas: HTMLCanvasElement) {
  const { data } = canvas.getContext('2d')!.getImageData(0, 0, canvas.width, 1);
  const seen = new Map<string, number>();
  for (let i = 0; i < data.length; i += 4) {
    if (data[i + 3] < 128) continue;
    const hex = toHex([data[i], data[i + 1], data[i + 2]] as Triple);
    seen.set(hex, (seen.get(hex) ?? 0) + 1);
  }
  return [...seen].sort((a, b) => b[1] - a[1])[0]?.[0] ?? '#ffffff';
}
