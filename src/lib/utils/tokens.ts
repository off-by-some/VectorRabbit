/** A design token's current value, for drawing on a canvas. Follows the theme. */
export const token = (name: `--token-${string}`) =>
  getComputedStyle(document.documentElement).getPropertyValue(name).trim();
