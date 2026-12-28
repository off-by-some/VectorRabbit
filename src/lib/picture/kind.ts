import { toLab, type Triple } from '$lib/editing/palette.js';
import type { Kind } from '$lib/projects/types';

type Pixels = Pick<ImageData, 'data' | 'width' | 'height'>;

const SPOTS = 6000;
// How far around a spot to look, in pixels: for grain, and for a nearby edge.
const NEAR = 2;
const FAR = 8;
// JPG smudges reach this far from an edge, so spots beyond it say more, when there are enough.
const CLEAR = 16;
const ENOUGH = 0.01;
// More change than this within FAR is an edge, which says nothing about grain.
const EDGE = 40;
// In doubt a picture is a photo, because that keeps its detail.
const CALM = 0.05;
const FLAT = 0.6;
const REST_FLAT = 0.8;
// Small pictures only have spots near edges, where even artwork is smudged.
const REST_FLAT_NEAR = 0.45;
// Painted or generated artwork is never quite flat, but unlike a photo it is almost flat everywhere.
const FAINT = 2;
const FAINT_EVERYWHERE = 0.9;
const REST_FAINT = 0.93;
// Artwork can carry a paper texture, but then only on a handful of colors.
const FEW = 3;
const SAME = 25;
const MOST = 0.95;

/** How much the pixels around a spot differ, 0 to 255. */
function range({ data, width }: Pixels, x: number, y: number, reach: number) {
  let widest = 0;
  for (let c = 0; c < 3; c++) {
    let low = 255;
    let high = 0;
    for (let v = y - reach; v <= y + reach; v++) {
      for (let i = ((v * width + x - reach) << 2) + c, n = 0; n <= 2 * reach; n++, i += 4) {
        const value = data[i];
        if (value < low) low = value;
        if (value > high) high = value;
      }
    }
    widest = Math.max(widest, high - low);
  }
  return widest;
}

/** The part of these spots with no more grain than this. Compression leaves a little, even on artwork. */
const flatness = (spots: { grain: number }[], most = 0) =>
  spots.length ? spots.filter(({ grain }) => grain <= most).length / spots.length : 1;

/** How much of a picture its few biggest colors cover, 0 to 1. */
function coverage(colors: Triple[]) {
  let left = colors;
  for (let i = 0; i < FEW && left.length; i++) {
    const seen = new Map<string, Triple[]>();
    for (const color of left) {
      const key = color.map((value) => Math.round(value / 4)).join();
      const group = seen.get(key);
      if (group) group.push(color);
      else seen.set(key, [color]);
    }
    const group = [...seen.values()].reduce((a, b) => (b.length > a.length ? b : a));
    const middle = [0, 1, 2].map((c) => group.reduce((sum, v) => sum + v[c], 0) / group.length);
    left = left.filter((v) => middle.reduce((sum, m, c) => sum + (m - v[c]) ** 2, 0) > SAME);
  }
  return 1 - left.length / colors.length;
}

/**
 * Artwork is perfectly flat away from its edges. A camera never is, though a photo may sit on a
 * flat backdrop. So the backdrop has to be flat, and so does the rest, unless it is a few colors.
 * Faint grain is fine when there is nothing stronger anywhere.
 */
export function guessKind(pixels: Pixels): Kind {
  const { data, width, height } = pixels;
  const step = Math.max(1, Math.sqrt((width * height) / SPOTS));
  const spots: { grain: number; color: number; clear: boolean }[] = [];
  let looked = 0;
  for (let v = FAR; v < height - FAR; v += step) {
    for (let u = FAR; u < width - FAR; u += step) {
      const [x, y] = [Math.floor(u), Math.floor(v)];
      const i = (y * width + x) * 4;
      if (data[i + 3] < 128) continue;
      looked++;
      if (range(pixels, x, y, FAR) >= EDGE) continue;
      const color = (data[i] << 16) | (data[i + 1] << 8) | data[i + 2];
      const inside = x >= CLEAR && y >= CLEAR && x < width - CLEAR && y < height - CLEAR;
      const clear = inside && range(pixels, x, y, CLEAR) < EDGE;
      spots.push({ grain: range(pixels, x, y, NEAR), color, clear });
    }
  }
  if (spots.length < looked * CALM) return 'photo';

  const seen = new Map<number, number>();
  for (const { color } of spots) seen.set(color, (seen.get(color) ?? 0) + 1);
  const backdrop = [...seen].reduce((a, b) => (b[1] > a[1] ? b : a), [0, 0])[0];
  const near = spots.filter(({ color }) => color !== backdrop);
  const clear = near.filter((spot) => spot.clear);
  const roomy = clear.length >= looked * ENOUGH;
  const rest = roomy ? clear : near;
  if (roomy && flatness(spots, FAINT) >= FAINT_EVERYWHERE && flatness(clear, FAINT) >= REST_FAINT) {
    return 'artwork';
  }
  if (flatness(spots) < FLAT) return 'photo';
  if (flatness(rest) >= (roomy ? REST_FLAT : REST_FLAT_NEAR)) return 'artwork';
  const colors = rest.map(({ color }) => toLab([color >> 16, (color >> 8) & 255, color & 255]));
  return coverage(colors) >= MOST ? 'artwork' : 'photo';
}
