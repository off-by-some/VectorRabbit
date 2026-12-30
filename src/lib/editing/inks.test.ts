import { beforeEach, describe, expect, it } from 'vitest';
import { readDoc, type Doc } from './edit.js';
import { gradientsIn, shownGradients, solidsIn, wearing } from './inks';

const gradient = (i: number, color: string) =>
  `<linearGradient id="g${i}" x1="0" y1="${i}" x2="9" y2="${i}" gradientUnits="userSpaceOnUse"><stop stop-color="${color}"/><stop offset="1" stop-color="#fff"/></linearGradient>\n`;
/** Rows of a picture, each as tall as its place in the list. */
const picture = (fills: string[], defs = '') =>
  readDoc(
    `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 9 99">\n<defs>\n${defs}</defs>\n<g fill="none" stroke-width="1.5">\n</g>\n` +
      fills
        .map((fill, i) => `<path fill="${fill}" d="M0 ${i * 20}l9 0l0 ${i + 1}l-9 0z"/>\n`)
        .join('') +
      '</svg>\n',
  );

describe('the squares of a picture', () => {
  let doc: Doc;
  beforeEach(() => {
    doc = picture(
      ['#e00', '#00e', '#00e001', 'url(#g0)', 'url(#g1)', 'url(#g2)'],
      gradient(0, '#e00') + gradient(1, '#e00') + gradient(2, '#0e0'),
    );
  });

  it('hold solid colors that are really in it, the largest first', () => {
    expect(solidsIn(doc)).toEqual(['#00e001', '#0000ee', '#ee0000']);
  });

  it('hold one gradient for all that have its colors', () => {
    expect(gradientsIn(doc, doc.first).map(({ paint }) => paint)).toEqual(['url(#g0)', 'url(#g2)']);
  });

  it('find every shape that has them', () => {
    const [shaded] = gradientsIn(doc, doc.first);
    const red = { paint: '#ee0000', gradient: null };

    expect(wearing(doc, doc.first, shaded).map(({ paint }) => paint)).toEqual([
      'url(#g0)',
      'url(#g1)',
    ]);
    expect(wearing(doc, doc.first, red).map(({ paint }) => paint)).toEqual(['#e00']);
  });

  it('hold the only color of a plain picture', () => {
    expect(solidsIn(picture(['#e00']))).toEqual(['#ee0000']);
  });

  it('always hold the gradient in hand', () => {
    const colors = Array.from({ length: 20 }, (_, i) => `#${(i + 10).toString(16)}0000`);
    const many = picture(
      colors.map((_, i) => `url(#g${i})`),
      colors.map((color, i) => gradient(i, color)).join(''),
    );
    const smallest = gradientsIn(many, many.first).at(-1)!.gradient;
    const shown = shownGradients(many, many.first, 6, smallest);

    expect(shown).toHaveLength(6);
    expect(shown.at(-1)!.gradient).toBe(smallest);
  });
});
