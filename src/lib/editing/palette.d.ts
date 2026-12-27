export type Triple = [number, number, number];
export interface Sample {
  w: number;
  lab: Triple;
}

export const MIN_COLORS: number;
export const MAX_COLORS: number;
export const MAX_SUGGESTED: number;
export function toLab(rgb: Triple): Triple;
export function toHex(rgb: Triple): string;
export function fromHex(hex: string): Triple;
export function readHex(text: string): string | null;
export function sampleColors(
  image: { data: Uint8ClampedArray; width: number; height: number },
  about?: number,
): Sample[];
export function suggestPalettes(samples: Sample[], most?: number): string[][];
export function missingColor(samples: Sample[], palette: string[]): string;
