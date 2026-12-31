import { expect, it } from 'vitest';
import { clickCounter, howOf } from './pointing';

const press = (about: Partial<PointerEvent>) => about as PointerEvent;

it('adds with Shift or a finger, and takes away with Alt', () => {
  expect(howOf(press({ pointerType: 'mouse' }))).toBe('replace');
  expect(howOf(press({ pointerType: 'mouse', shiftKey: true }))).toBe('toggle');
  expect(howOf(press({ pointerType: 'touch' }))).toBe('toggle');
  expect(howOf(press({ pointerType: 'mouse', altKey: true }))).toBe('remove');
});

it('goes into a group on a double tap, as on a double click', () => {
  expect(howOf(press({ pointerType: 'touch' }), true)).toBe('replace');
});

it('counts two clicks in one place as a double, and a third as a new one', () => {
  const isAgain = clickCounter();
  const at = (timeStamp: number, x = 0) => isAgain(press({ timeStamp }), { x, y: 0 });
  expect([at(1000), at(1200), at(1400)]).toEqual([false, true, false]);
  expect([at(3000), at(3200, 80), at(9000, 80)]).toEqual([false, false, false]);
});
