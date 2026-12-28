import { beforeEach, describe, expect, it } from 'vitest';
import {
  countShapes,
  inside,
  isFolder,
  join,
  merged,
  part,
  present,
  writeRabbit,
  type Folder,
  type Grouping,
  type Unit,
} from './folders';
import { COATS, dress, EVERY_PIECE, type Piece } from './rabbit';

const look = dress(COATS[0]);
const FACE: Piece[] = ['head', 'blaze', 'muzzle', 'mouth'];
const ears: Folder = { name: 'Ears', kids: ['ear-left', 'ear-right'] };

const names = (units: Unit[]) => units.map((unit) => (isFolder(unit) ? unit.name : unit));

/** As the visitor finds it: the ears are grouped, and the face is selected. */
let start: Grouping;
beforeEach(() => {
  start = { units: [ears, ...FACE], chosen: FACE };
});
/** After pressing Group twice. */
const whole = () => join(join(start));

describe('grouping the rabbit', () => {
  it('makes a face of its pieces first', () => {
    expect(join(start).made).toBe('Face');
  });

  it('selects what is left, so that the next press makes the whole rabbit', () => {
    const { made, units } = join(join(start));

    expect(made).toBe('Rabbit');
    expect(names((units[0] as Folder).kids)).toEqual(['Ears', 'Face']);
  });

  it('does nothing once the rabbit is whole', () => {
    const rabbit = whole();

    expect(join(rabbit)).toBe(rabbit);
  });

  it('takes loose pieces into a group that is selected with them', () => {
    const { units } = join({ units: start.units, chosen: ['ear-left', 'ear-right', 'head'] });

    expect(inside(units.at(-1)!)).toEqual(['ear-left', 'ear-right', 'head']);
  });
});

describe('ungrouping the rabbit', () => {
  it('opens the outermost group only', () => {
    expect(names(part(whole()).units)).toEqual(['Ears', 'Face']);
  });

  it('ends with loose pieces', () => {
    expect(names(part(part(whole())).units).sort()).toEqual([...EVERY_PIECE].sort());
  });
});

describe('removing pieces', () => {
  it('drops a group that is left empty', () => {
    expect(present(start.units, ['ear-left', 'ear-right'])).toEqual(FACE);
  });

  it('keeps the rest of a group', () => {
    expect(present([ears], ['ear-left'])).toEqual([{ name: 'Ears', kids: ['ear-right'] }]);
  });
});

describe('counting shapes', () => {
  it('counts one color in a group as one shape', () => {
    // Both ears share their fur and their trim.
    expect(merged(ears, look).map(({ count }) => count)).toEqual([2, 2]);
  });

  it('counts the same color again in another group', () => {
    const [rabbit] = whole().units;
    const single: Folder = { name: 'All', kids: EVERY_PIECE };

    expect(countShapes(rabbit, look)).toBe(5);
    expect(countShapes(single, look)).toBe(3);
  });
});

describe('saving the rabbit', () => {
  /** With the name of each drawing in place of its outline. */
  const save = (units: Unit[], colors = look) => writeRabbit(units, colors, (key) => `[${key}]`);

  it.each(COATS)('writes the groups inside each other in $label', (coat) => {
    expect(save(whole().units, dress(coat))).toMatch(
      /<g id="Rabbit"><g id="Ears">.*<\/g><g id="Face">.*<\/g><\/g>/,
    );
  });

  it('writes one path for each color in a group', () => {
    const svg = save(whole().units);

    expect(svg).toContain('<path d="[ear-left][ear-right]"');
    expect(svg).toContain('<path d="[muzzle][eyes]"');
  });

  it('writes the pieces one by one when a group would hide something', () => {
    // The blaze and the muzzle go between the head and the mouth.
    const { units } = join({ units: [...EVERY_PIECE], chosen: ['head', 'mouth'] });
    const svg = save(units);

    const drawn = ['head', 'blaze', 'muzzle', 'smile'].map((key) => svg.indexOf(`[${key}]`));
    expect(drawn).toEqual([...drawn].sort((a, b) => a - b));
    expect(drawn).not.toContain(-1);
  });
});
