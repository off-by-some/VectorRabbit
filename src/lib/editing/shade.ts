// One color, darker or lighter. Pure functions: no page, no engine.
import { fromHex, toHex, type Triple } from './palette.js';

export interface Shade {
  /** Around the color wheel, in degrees. */
  hue: number;
  /** From gray at 0 to vivid at 1. */
  strength: number;
  /** From black at 0 to white at 1. */
  light: number;
}

/** How much darker or lighter the second color of a new gradient is. */
const STEP = 0.27;

export function readShade(hex: string): Shade {
  const [r, g, b] = fromHex(hex).map((part) => part / 255);
  const [most, least] = [Math.max(r, g, b), Math.min(r, g, b)];
  const spread = most - least;
  const light = (most + least) / 2;
  if (!spread) return { hue: 0, strength: 0, light };
  const sixth =
    most === r ? (g - b) / spread + 6 : most === g ? (b - r) / spread + 2 : (r - g) / spread + 4;
  return {
    hue: (sixth % 6) * 60,
    strength: spread / (1 - Math.abs(2 * light - 1)),
    light,
  };
}

export function writeShade({ hue, strength, light }: Shade) {
  const most = strength * Math.min(light, 1 - light);
  const part = (offset: number) => {
    const k = (offset + hue / 30) % 12;
    return Math.round(255 * (light - most * Math.max(-1, Math.min(k - 3, 9 - k, 1))));
  };
  return toHex([part(0), part(8), part(4)] as Triple);
}

/** The same color clearly darker, or lighter if it is dark: it suits any color it is next to. */
export function shadeOf(hex: string) {
  const shade = readShade(hex);
  return writeShade({ ...shade, light: shade.light + (shade.light > 0.5 ? -STEP : STEP) });
}
