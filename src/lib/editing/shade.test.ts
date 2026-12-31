import { describe, expect, it } from 'vitest';
import { readShade, shadeOf, writeShade } from './shade';

const COLORS = ['#000000', '#ffffff', '#808080', '#fdf3ea', '#8a4378', '#b92f4c', '#2f3077'];

describe('a shade', () => {
  it('is the same color when it is written again', () => {
    for (const hex of COLORS) expect(writeShade(readShade(hex))).toBe(hex);
  });

  it('runs from black to white through the color', () => {
    const shade = readShade('#8a4378');

    expect(writeShade({ ...shade, light: 0 })).toBe('#000000');
    expect(writeShade({ ...shade, light: 1 })).toBe('#ffffff');
  });

  it('is darker for a light color and lighter for a dark one', () => {
    for (const hex of COLORS) {
      const [before, after] = [readShade(hex).light, readShade(shadeOf(hex)).light];

      if (before > 0.5) expect(after).toBeLessThan(before - 0.2);
      else expect(after).toBeGreaterThan(before + 0.2);
    }
  });
});
