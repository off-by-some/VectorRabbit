import { beforeEach, describe, expect, it } from 'vitest';
import {
  canGroup,
  chainOf,
  colorOf,
  gradientOf,
  group,
  hasGradient,
  inside,
  members,
  pieces,
  readDoc,
  recolor,
  remove,
  rename,
  sameColor,
  setHidden,
  shown,
  ungroup,
  withGroups,
  writeSvg,
  type Doc,
  type EditState,
  type Shape,
} from './edit.js';
import { readGradient } from './gradient';

// Four tiles as the tracer writes them: neighbors share an edge, once each way.
//   red | blue      The edge between these two is a curve.
//   red | black
const TILES = `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 20 20" width="20" height="20" preserveAspectRatio="none">
<defs>
</defs>
<g fill="none" stroke-width="1.5">
</g>
<path fill="#e00" d="M0 0l10 0c3 3 3 7 0 10l-10 0l0-10z"/>
<path fill="#00e" d="M10 0l10 0l0 10l-10 0c3-3 3-7 0-10z"/>
<path fill="#e00" d="M0 10l10 0l0 10l-10 0l0-10z"/>
<path fill="#0a0a0b" d="M10 10l10 0l0 10l-10 0l0-10z"/>
</svg>
`;

const outlines = (svg: string) =>
  [...svg.matchAll(/<path fill="[^"]+" d="([^"]+)"/g)].map(([, d]) => d);
const loops = ({ d }: Shape) => d.split('M').length - 1;
const paints = (shapes: Shape[]) => shapes.map(({ paint }) => paint).sort();
const area = (shapes: Shape[]) => shapes.reduce((sum, shape) => sum + shape.area, 0);
const names = ({ groups }: EditState) => groups.map(({ name }) => name);
/** The same tile in a later state. */
const again = (state: EditState, tile: Shape) => state.shapes.find(({ d }) => d === tile.d)!;

let doc: Doc;
let red: Shape;
let blue: Shape;
let lowerRed: Shape;
let black: Shape;
beforeEach(() => {
  doc = readDoc(TILES);
  [red, blue, lowerRed, black] = doc.first.shapes;
});

/** The four tiles in other colors. */
const painted = (...colors: string[]) =>
  colors.reduce((state, hex, i) => recolor(doc, state, [state.shapes[i]], hex).state, doc.first);

describe('reading and writing an SVG', () => {
  it('keeps every outline', () => {
    expect(outlines(writeSvg(doc, doc.first)).sort()).toEqual(outlines(TILES).sort());
  });

  it('keeps every hundredth of a pixel', () => {
    const fine = TILES.replace('c3 3 3 7 0 10', 'c3.01 3.25 2.5 7.07 0 10').replace(
      'c3-3 3-7 0-10',
      'c2.5-2.93 3.01-6.75 0-10',
    );
    const read = readDoc(fine);

    expect(outlines(writeSvg(read, read.first)).sort()).toEqual(outlines(fine).sort());
  });

  it('measures the area of the shapes, curves included', () => {
    expect(area(doc.first.shapes)).toBe(400);
    expect(red.area).toBeGreaterThan(100);
  });
});

describe('selecting shapes', () => {
  it('finds those of the very same color', () => {
    expect(sameColor(doc, doc.first, red)).toEqual([red, lowerRed]);
  });

  it('finds similar colors within reach, if asked to', () => {
    const state = painted('#101012');
    const [dark] = state.shapes;

    expect(sameColor(doc, state, dark)).toHaveLength(1);
    expect(sameColor(doc, state, dark, 5)).toHaveLength(2);
  });

  it('finds a gradient by every color in it, not only its average', () => {
    const read = readDoc(
      TILES.replace(
        '<defs>\n',
        '<defs>\n<linearGradient id="g0" x1="0" y1="0" x2="10" y2="0" gradientUnits="userSpaceOnUse"><stop stop-color="#000"/><stop offset="1" stop-color="#fff"/></linearGradient>\n',
      )
        .replace('#e00"', 'url(#g0)"')
        .replace('#00e"', '#808080"'),
    );
    const [shaded, gray] = read.first.shapes;

    expect(sameColor(read, read.first, gray, 30)).not.toContain(shaded);
  });

  it('finds those that lie in a box', () => {
    expect(inside(doc.first, [-1, -1, 21, 11])).toEqual([red, blue]);
  });

  it('takes the rest of the group along', () => {
    const { state, picked } = group(doc, doc.first, [blue, lowerRed]);

    expect(withGroups(state, [picked[0]])).toEqual(picked);
  });

  it('knows a color by its full code', () => {
    expect(colorOf(doc, blue)).toBe('#0000ee');
  });
});

describe('grouping shapes', () => {
  describe('of one color', () => {
    it('makes one shape, without the edge they shared', () => {
      const { picked } = group(doc, doc.first, [red, lowerRed]);

      expect(picked).toHaveLength(1);
      expect(loops(picked[0])).toBe(1);
    });

    it('covers the same area as before', () => {
      const { state, picked } = group(doc, doc.first, [red, lowerRed]);

      expect(area(picked)).toBe(red.area + lowerRed.area);
      expect(area(state.shapes)).toBe(400);
    });

    it('makes one shape even if they share no edge', () => {
      const state = painted('#ee0000', '#0000ee', '#00ee00', '#ee0000');
      const { picked } = group(doc, state, [state.shapes[0], state.shapes[3]]);

      expect(picked).toHaveLength(1);
      expect(picked[0].area).toBe(red.area + black.area);
    });
  });

  describe('of several colors', () => {
    it('keeps one shape for each color', () => {
      expect(paints(group(doc, doc.first, doc.first.shapes).picked)).toEqual([
        '#00e',
        '#0a0a0b',
        '#e00',
      ]);
    });

    it('merges shades that look the same', () => {
      const state = painted('#83c4c0', '#0000ee', '#83c5c1');

      expect(paints(group(doc, state, state.shapes).picked)).toEqual([
        '#00e',
        '#0a0a0b',
        '#83c4c0',
      ]);
    });

    it('keeps shades apart that look different', () => {
      const state = painted('#606060', '#d02020', '#6c6c6c', '#dc3030');

      expect(group(doc, state, state.shapes).picked).toHaveLength(4);
    });

    it('merges different shades that were picked as one color', () => {
      const state = painted('#606060', '#d02020', '#6c6c6c', '#dc3030');
      const [grey, crimson] = state.shapes;
      const seeds = [
        { shape: grey, reach: 8 },
        { shape: crimson, reach: 8 },
      ];

      expect(group(doc, state, state.shapes, seeds).picked).toHaveLength(2);
    });
  });

  it('keeps shapes apart that differ in opacity', () => {
    const glass = { ...red, alpha: 0.5 };
    const state = { ...doc.first, shapes: [glass, blue, lowerRed, black] };

    expect(group(doc, state, [glass, lowerRed]).picked).toHaveLength(2);
  });

  describe('with gradients', () => {
    const gradient = (id: string, from: string, to: string) =>
      `<linearGradient id="${id}" x1="0" y1="0" x2="0" y2="20" gradientUnits="userSpaceOnUse"><stop stop-color="${from}"/><stop offset="1" stop-color="${to}"/></linearGradient>\n`;
    /** The upper left tile gets the gradient, and the lower left one a gray of its own. */
    const withGradient = (from: string, to: string) =>
      readDoc(
        TILES.replace('<defs>\n', `<defs>\n${gradient('g0', from, to)}`)
          .replace('#e00"', 'url(#g0)"')
          .replace('#e00"', '#808080"'),
      );

    it('merges one that is too faint to see with its color', () => {
      const read = withGradient('#808080', '#818181');
      const [faint, , gray] = read.first.shapes;

      expect(group(read, read.first, [faint, gray]).picked).toHaveLength(1);
    });

    it('never merges one that shows, even if the color was picked with a wide reach', () => {
      const read = withGradient('#404040', '#c0c0c0');
      const [steep, , gray] = read.first.shapes;
      const seeds = [{ shape: gray, reach: 20 }];

      expect(group(read, read.first, [steep, gray], seeds).picked).toHaveLength(2);
    });
  });

  describe('with pieces of one gradient', () => {
    const line = (id: string, ends: string, from: string, to: string) =>
      `<linearGradient id="${id}" ${ends} gradientUnits="userSpaceOnUse"><stop stop-color="${from}"/><stop offset="1" stop-color="${to}"/></linearGradient>\n`;
    const ball = (id: string, x: number, y: number) =>
      `<radialGradient id="${id}" cx="${x}" cy="${y}" r="5" gradientUnits="userSpaceOnUse"><stop stop-color="#fff"/><stop offset="1" stop-color="#00e"/></radialGradient>\n`;
    /** Two of the tiles get a gradient each: the upper left one, and the lower right one. */
    const withPieces = (...rows: [string, string]) =>
      readDoc(
        TILES.replace('<defs>\n', `<defs>\n${rows.join('')}`)
          .replace('#e00"', 'url(#g0)"')
          .replace('#0a0a0b"', 'url(#g1)"'),
      );
    const join = (read: Doc) => {
      const [upper, , , lower] = read.first.shapes;
      return group(read, read.first, [upper, lower]);
    };

    it('makes one shape with one gradient through all of them', () => {
      const read = withPieces(
        line('g0', 'x1="0" y1="0" x2="12.5" y2="0"', '#000', '#9f9f9f'),
        line('g1', 'x1="10" y1="0" x2="20" y2="0"', '#808080', '#fff'),
      );
      const { picked } = join(read);

      expect(picked).toHaveLength(1);
      expect(gradientOf(read, picked[0])).toMatchObject({ from: [0, 0], to: [20, 0] });
    });

    it('makes one of them even if they were found the other way around', () => {
      const read = withPieces(
        line('g0', 'x1="0" y1="0" x2="12.5" y2="0"', '#000', '#9f9f9f'),
        line('g1', 'x1="20" y1="0" x2="10" y2="0"', '#fff', '#808080'),
      );

      expect(join(read).picked).toHaveLength(1);
    });

    it('keeps two apart that only meet, and go on differently', () => {
      const read = withPieces(
        line('g0', 'x1="0" y1="0" x2="10" y2="0"', '#000', '#808080'),
        line('g1', 'x1="10" y1="0" x2="20" y2="0"', '#808080', '#400000'),
      );

      expect(join(read).picked).toHaveLength(2);
    });

    it('keeps two balls apart, though their edges look the same', () => {
      expect(join(withPieces(ball('g0', 5, 5), ball('g1', 15, 15))).picked).toHaveLength(2);
    });

    it('gives back what each of them had', () => {
      const read = withPieces(
        line('g0', 'x1="0" y1="0" x2="12.5" y2="0"', '#000', '#9f9f9f'),
        line('g1', 'x1="10" y1="0" x2="20" y2="0"', '#808080', '#fff'),
      );
      const { state, picked } = join(read);

      expect(paints(ungroup(read, state, picked).picked)).toEqual(['url(#g0)', 'url(#g1)']);
    });
  });

  describe('when some are in a group already', () => {
    let state: EditState;
    let picked: Shape[];
    beforeEach(() => {
      ({ state, picked } = group(doc, doc.first, [red, blue]));
      state = rename(state, state.groups[0].id, 'Mountains');
    });

    it('has nothing to do for a whole group on its own', () => {
      expect(canGroup(state, picked)).toBe(false);
    });

    it('takes loose shapes into the group, which keeps its name', () => {
      const larger = group(doc, state, [...picked, again(state, lowerRed)]);

      expect(names(larger.state)).toEqual(['Mountains']);
      expect(pieces(larger.picked)).toBe(3);
    });

    it('merges the loose shapes with those of their color', () => {
      const larger = group(doc, state, [...picked, again(state, lowerRed)]);

      expect(paints(larger.picked)).toEqual(['#00e', '#e00']);
    });
  });
});

describe('ungrouping', () => {
  it('brings back every piece that was merged', () => {
    const once = group(doc, doc.first, [red, lowerRed]);
    const twice = group(doc, once.state, [...once.picked, again(once.state, blue)]);
    const { state } = ungroup(doc, twice.state, twice.picked);

    expect(state.groups).toEqual([]);
    expect(state.shapes.map(({ d }) => d).sort()).toEqual(outlines(TILES).sort());
  });

  it('gives back the colors that were merged', () => {
    const state = painted('#606060', '#d02020', '#6c6c6c', '#dc3030');
    const seeds = [{ shape: state.shapes[0], reach: 8 }];
    const merged = group(doc, state, state.shapes, seeds);

    expect(paints(ungroup(doc, merged.state, merged.picked).picked)).toEqual(paints(state.shapes));
  });

  it('leaves the pieces selected', () => {
    const { state, picked } = group(doc, doc.first, [red, lowerRed]);

    expect(ungroup(doc, state, picked).picked).toHaveLength(2);
  });
});

describe('groups in groups', () => {
  // The boat is a sail, of red and blue, and a hull, of the lower red. Black is loose in it.
  let state: EditState;
  let sail: number;
  let boat: number;
  beforeEach(() => {
    const first = group(doc, doc.first, [red, blue]);
    const second = group(doc, first.state, [again(first.state, lowerRed)]);
    const all = group(doc, second.state, second.state.shapes);
    [sail, boat] = [first.id!, all.id!];
    state = rename(all.state, sail, 'Sail');
    state = rename(state, second.id!, 'Hull');
    state = rename(state, boat, 'Boat');
  });

  it('knows which groups a group is in', () => {
    expect(chainOf(state, sail)).toEqual([boat, sail]);
  });

  it('keeps the same color apart in different groups', () => {
    expect(state.shapes).toHaveLength(4);
  });

  it('writes them inside each other', () => {
    const svg = writeSvg(doc, state);
    const order = [...svg.matchAll(/<g id="([^"]+)"|<\/g>/g)].map(([tag, id]) => id || tag);

    // The first closing tag belongs to the lines under the shapes.
    expect(order).toEqual(['</g>', 'Boat', 'Sail', '</g>', 'Hull', '</g>', '</g>']);
  });

  it('tells for each part of the file which group it is in', () => {
    const svg = writeSvg(doc, state);

    expect(svg).toMatch(/<g id="Sail" data-id="Boat">\n<path [^>]*data-id="Sail"\/>/);
  });

  it('selects one level deeper each time a group is entered', () => {
    const selected = (entered?: number) => withGroups(state, [again(state, red)], entered).length;

    expect([selected(), selected(boat), selected(sail)]).toEqual([4, 2, 1]);
  });

  it('ungroups one level at a time', () => {
    const open = ungroup(doc, state, state.shapes).state;

    expect(open.groups.map(({ name, parent }) => [name, parent])).toEqual([
      ['Sail', null],
      ['Hull', null],
    ]);
  });

  it('moves shapes to the group around the one that is ungrouped', () => {
    const open = ungroup(doc, state, members(state, sail)).state;

    expect(names(open).sort()).toEqual(['Boat', 'Hull']);
    expect(again(open, red).group).toBe(boat);
  });

  it('hides everything in a hidden group', () => {
    expect(shown(setHidden(state, boat, true)).shapes).toEqual([]);
  });
});

describe('hiding a group', () => {
  let state: EditState;
  let hidden: EditState;
  beforeEach(() => {
    ({ state } = group(doc, doc.first, [red]));
    hidden = setHidden(state, state.groups[0].id, true);
  });

  it('leaves its shapes out of the picture', () => {
    expect(shown(hidden).shapes).toHaveLength(3);
  });

  it('leaves it out of the file', () => {
    const svg = writeSvg(doc, hidden);

    expect(outlines(svg)).toHaveLength(3);
    expect(svg).not.toContain('Group-1');
  });

  it('can be undone', () => {
    const back = setHidden(hidden, state.groups[0].id, false);

    expect(writeSvg(doc, back)).toBe(writeSvg(doc, state));
  });
});

describe('naming groups', () => {
  it('writes the name with the shapes', () => {
    const { state, id } = group(doc, doc.first, [red]);

    expect(writeSvg(doc, rename(state, id!, 'Left ear'))).toMatch(
      /<g id="Left-ear">\n<path [^>]* data-id="Left ear"\/>/,
    );
  });

  it('makes safe ids of names with special characters, without losing the name', () => {
    const { state, id } = group(doc, doc.first, [red]);
    const svg = writeSvg(doc, rename(state, id!, ' 1 "Big" & <beak> '));

    expect(svg).toContain('<g id="Big-beak">');
    expect(svg).toContain('data-id=" 1 &#34;Big&#34; &#38; &#60;beak&#62; "');
  });

  it('gives groups of the same name different ids', () => {
    const first = group(doc, doc.first, [red]);
    const second = group(doc, first.state, [again(first.state, blue)]);
    const state = rename(rename(second.state, first.id!, 'Ear'), second.id!, 'Ear');

    expect(writeSvg(doc, state).match(/<g id="[^"]+"/g)).toEqual(['<g id="Ear"', '<g id="Ear-2"']);
  });
});

describe('recoloring', () => {
  it('makes one shape of a group that is given one color', () => {
    const { state, picked } = group(doc, doc.first, doc.first.shapes);
    const white = recolor(doc, state, picked, '#ffffff');

    expect(white.picked).toHaveLength(1);
    expect(white.picked[0].area).toBe(400);
  });
});

describe('giving shapes a gradient', () => {
  const MADE =
    '<linearGradient x1="0" y1="0" x2="20" y2="0" gradientUnits="userSpaceOnUse"><stop stop-color="#ff0000"/><stop offset="1" stop-color="#0000ff"/></linearGradient>';

  it('writes it once, however many shapes have it', () => {
    const { state } = recolor(doc, doc.first, [red, blue], MADE);
    const svg = writeSvg(doc, state);

    expect(svg.match(/<linearGradient id="g0" x1=/g)).toHaveLength(1);
    expect(svg.match(/<path fill="url\(#g0\)"/g)).toHaveLength(2);
  });

  it('is read back as the same gradient', () => {
    const svg = writeSvg(doc, recolor(doc, doc.first, [red], MADE).state);
    const read = readDoc(svg);
    const shape = read.first.shapes.find(({ paint }) => paint.startsWith('url'))!;

    expect(gradientOf(read, shape)).toEqual(readGradient(MADE));
  });

  it('makes one shape of a group', () => {
    const { state, picked } = group(doc, doc.first, [red, blue]);

    expect(recolor(doc, state, picked, MADE).picked).toHaveLength(1);
  });

  it('never takes the name of a gradient or a group that is there', () => {
    const { state, id } = group(doc, doc.first, [red]);
    const named = rename(state, id!, 'g0');
    const svg = writeSvg(doc, recolor(doc, named, [again(named, blue)], MADE).state);
    const ids = [...svg.matchAll(/ id="([^"]+)"/g)].map(([, name]) => name);

    expect(new Set(ids).size).toBe(ids.length);
  });
});

describe('removing shapes', () => {
  it('leaves a hole', () => {
    const { state } = remove(doc.first, [blue]);

    expect(outlines(writeSvg(doc, state))).toHaveLength(3);
    expect(state.cut).toBe(true);
  });

  it('does not change the state before it, so it can be undone', () => {
    const before = writeSvg(doc, doc.first);
    remove(doc.first, [blue]);

    expect(writeSvg(doc, doc.first)).toBe(before);
  });
});

describe('a color that fades out', () => {
  const FADE =
    '<linearGradient id="g0" x1="0" y1="0" x2="10" y2="0" gradientUnits="userSpaceOnUse"><stop stop-color="#e00"/><stop offset="1" stop-color="#e00" stop-opacity="0.2"/></linearGradient>\n';
  let faded: Shape;
  beforeEach(() => {
    doc = readDoc(
      TILES.replace('<defs>\n', `<defs>\n${FADE}`).replace(
        'path fill="#e00"',
        'path fill="url(#g0)"',
      ),
    );
    [faded, , lowerRed] = doc.first.shapes;
  });

  it('does not merge with the solid color', () => {
    expect(group(doc, doc.first, [faded, lowerRed]).picked).toHaveLength(2);
  });

  it('draws no line under its edges, which would shine through', () => {
    expect(writeSvg(doc, doc.first)).not.toMatch(/<path stroke="url/);
  });

  it('is as see-through as it was on average once recolored', () => {
    const [recolored] = recolor(doc, doc.first, [faded], '#123456').picked;

    expect(recolored).toMatchObject({ paint: '#123456', alpha: 0.6 });
  });
});

describe('a round gradient of many colors', () => {
  const ROUND =
    '<radialGradient id="g0" cx="0" cy="0" r="1" gradientTransform="matrix(9 0 0 5 10 10)" gradientUnits="userSpaceOnUse">' +
    '<stop offset="0.5" stop-color="#f00"/><stop offset="0.75" stop-color="#0f0"/><stop offset="1" stop-color="#00f"/></radialGradient>\n';
  let doc: Doc;
  let shape: Shape;
  beforeEach(() => {
    doc = readDoc(
      TILES.replace('<defs>\n', `<defs>\n${ROUND}`).replace('fill="#e00"', 'fill="url(#g0)"'),
    );
    shape = doc.first.shapes.find(({ paint }) => paint === 'url(#g0)')!;
  });

  it('has all of its stops', () => {
    expect(readGradient(ROUND).stops.map(({ at }) => at)).toEqual([0.5, 0.75, 1]);
    expect(hasGradient(doc, [shape])).toBe(true);
  });

  it('goes by its average color, not only that of its ends', () => {
    expect(colorOf(doc, shape)).toBe('#9f4020');
  });

  it('is written as it was read', () => {
    expect(writeSvg(doc, doc.first)).toContain(ROUND);
  });

  it('is gone once the shape has another color', () => {
    const { state } = recolor(doc, doc.first, [shape], '#123456');

    expect(writeSvg(doc, state)).not.toContain('radialGradient');
  });
});
