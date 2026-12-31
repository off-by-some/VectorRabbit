import { describe, expect, it } from 'vitest';
import {
  alongOf,
  carriedOn,
  colorAt,
  gradientFrom,
  placeOf,
  readGradient,
  refitted,
  reversed,
  roomiest,
  turnedInto,
  withHandleAt,
  withoutStop,
  withStopAdded,
  withStopAt,
  writeGradient,
  type Gradient,
} from './gradient';

const stop = (at: number, color: string) => ({ at, color, opacity: 1 });
const LINE: Gradient = {
  kind: 'straight',
  from: [0, 0],
  to: [100, 0],
  width: 0,
  stops: [stop(0, '#000000'), stop(0.5, '#ff0000'), stop(1, '#ffffff')],
};
const OVAL: Gradient = { ...LINE, kind: 'round', from: [50, 50], to: [90, 50], width: 20 };
const ats = ({ stops }: Gradient) => stops.map(({ at }) => at);

describe('the text of a gradient', () => {
  it.each([
    ['straight', LINE],
    ['round', { ...OVAL, width: 40 }],
    ['oval', OVAL],
    ['slanted oval', { ...OVAL, to: [74, 82] as [number, number] }],
    ['see-through', { ...LINE, stops: [{ ...LINE.stops[0], opacity: 0.5 }, LINE.stops[2]] }],
  ])('says everything about a %s one', (_, gradient) => {
    expect(readGradient(writeGradient(gradient))).toEqual(gradient);
  });

  it('is read as the tracer writes it, short colors and all', () => {
    const row =
      '<radialGradient id="g0" cx="5" cy="6" r="7" gradientUnits="userSpaceOnUse"><stop stop-color="#f80"/><stop offset="1" stop-color="#00ff01"/></radialGradient>';

    expect(readGradient(row)).toMatchObject({ kind: 'round', from: [5, 6], to: [12, 6], width: 7 });
    expect(readGradient(row).stops[0].color).toBe('#ff8800');
  });
});

describe('places along a gradient', () => {
  it('run from its start to its end', () => {
    expect(alongOf(LINE, [25, 80])).toBe(0.25);
    expect(placeOf(LINE, 0.25)).toEqual([25, 0]);
  });

  it('reach the rim of an oval at 1, in every direction', () => {
    expect(alongOf(OVAL, [10, 50])).toBeCloseTo(1);
    expect(alongOf(OVAL, [50, 70])).toBeCloseTo(1);
  });

  it('have the color between the two stops around them', () => {
    expect(colorAt(LINE, 0.25)).toEqual([127.5, 0, 0, 1]);
    expect(colorAt(LINE, 3)).toEqual([255, 255, 255, 1]);
  });
});

describe('changing a gradient', () => {
  it('adds a color that changes nothing yet', () => {
    const { gradient, index } = withStopAdded(LINE, 0.25);

    expect(index).toBe(1);
    expect(gradient.stops[1]).toEqual(stop(0.25, '#800000'));
  });

  it('keeps colors in order, however far one is slid', () => {
    expect(ats(withStopAt(LINE, 1, 9))).toEqual([0, 0.99, 1]);
    expect(ats(withStopAt(LINE, 1, -9))).toEqual([0, 0.01, 1]);
  });

  it('keeps at least two colors', () => {
    const two = withoutStop(LINE, 1);

    expect(ats(two)).toEqual([0, 1]);
    expect(withoutStop(two, 0)).toBe(two);
  });

  it('is the same again when reversed twice', () => {
    expect(reversed(reversed(LINE))).toEqual(LINE);
  });

  it('reaches the edges of its shape when it becomes round', () => {
    expect(turnedInto(LINE, 'round', [0, 0, 200, 100])).toMatchObject({
      from: [100, 50],
      to: [200, 50],
      width: 50,
    });
  });

  it('starts from a solid color, and fades into a shade of it', () => {
    const made = gradientFrom('#fdf3ea', 'straight', [0, 0, 200, 100]);

    expect(made).toMatchObject({ kind: 'straight', from: [100, 0], to: [100, 100] });
    expect(made.stops[0]).toEqual(stop(0, '#fdf3ea'));
    expect(made.stops[1].color).not.toBe('#fdf3ea');
  });

  it('puts one more color where there is most room, while there is any', () => {
    const wide = withStopAt(LINE, 1, 0.2);

    expect(roomiest(wide)).toBeCloseTo(0.6);
    let full = LINE;
    for (let at = roomiest(full); at !== null; at = roomiest(full))
      full = withStopAdded(full, at).gradient;
    expect(ats(full)).toEqual([...new Set(ats(full))].sort((a, b) => a - b));
  });

  it('is stretched along with its shape', () => {
    expect(refitted(OVAL, [0, 0, 100, 100], [0, 0, 200, 300])).toMatchObject({
      from: [100, 150],
      to: [180, 150],
      width: 60,
    });
  });
});

describe('the handles on the picture', () => {
  it('turn a straight one around its other end', () => {
    expect(withHandleAt(LINE, 2, [0, 60])).toMatchObject({ from: [0, 0], to: [0, 60] });
  });

  it('put the first color where it is dragged, even if it is not at the start', () => {
    const late = withStopAt(LINE, 0, 0.2);
    const moved = withHandleAt(late, 0, [40, 0]);

    expect(placeOf(moved, 0.2)[0]).toBeCloseTo(40);
    expect(placeOf(moved, 1)[0]).toBeCloseTo(100);
  });

  it('slide a color in the middle, and leave the line alone', () => {
    const moved = withHandleAt(LINE, 1, [70, 30]);

    expect(ats(moved)).toEqual([0, 0.7, 1]);
    expect(moved.to).toEqual(LINE.to);
  });

  it('move a round one by its center, and squash it from the side', () => {
    expect(withHandleAt(OVAL, 0, [60, 60])).toMatchObject({ from: [60, 60], to: [100, 60] });
    expect(withHandleAt(OVAL, 'side', [50, 15])).toMatchObject({ to: OVAL.to, width: 35 });
  });

  it('keep an oval in proportion when it grows', () => {
    expect(withHandleAt(OVAL, 2, [130, 50])).toMatchObject({ to: [130, 50], width: 40 });
  });
});

describe('carrying a gradient on', () => {
  const part = (from: number, to: number, a: string, b: string): Gradient => ({
    ...LINE,
    from: [from, 0],
    to: [to, 0],
    stops: [stop(0, a), stop(1, b)],
  });

  it('goes as far as the other reaches, on either side', () => {
    const whole = carriedOn(part(40, 60, '#666666', '#999999'), part(0, 100, '#000000', '#ffffff'));

    expect(whole).toMatchObject({ from: [0, 0], to: [100, 0] });
    expect(whole.stops).toEqual([stop(0, '#000000'), stop(1, '#ffffff')]);
  });

  it('is nothing new when the other lies within it', () => {
    const whole = part(0, 100, '#000000', '#ffffff');

    expect(carriedOn(whole, part(40, 60, '#666666', '#999999'))).toBe(whole);
  });
});
