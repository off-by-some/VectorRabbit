import { describe, expect, it } from 'vitest';
import { AIR, blinkAt, fidget, headMoved, pose, SETTLED, STANDING, swayAt } from './gait';

const moved = (sway: number, blink: number) =>
  [...fidget(STANDING, sway, blink)].flatMap((value, i) =>
    Math.abs(value - STANDING[i]) > 0.01 ? [i] : [],
  );

it('keeps what he wears where his head is', () => {
  expect(headMoved(STANDING)).toEqual({ x: 0, y: 0 });
  const [there, up] = [headMoved(pose(AIR)), headMoved(pose(AIR, AIR, 0, -70))];
  expect(there.x).toBeGreaterThan(0);
  expect(up.y - there.y).toBeCloseTo(-70);
});

describe('the rabbit once he has stopped', () => {
  it('swings his ears past him, back, and to rest', () => {
    expect([0, 0.19, 0.33, 0.47, 0.61].map(swayAt).map(Math.sign)).toEqual([0, 1, -1, 1, 0]);
  });

  it('blinks twice, after his ears are still', () => {
    expect([0.61, 1.17, 1.3, 1.44].map(blinkAt)).toEqual([0, 1, 0, 1]);
  });

  it('ends as he stands', () => {
    expect([swayAt(SETTLED), blinkAt(SETTLED)]).toEqual([0, 0]);
    expect(moved(0, 0)).toEqual([]);
  });

  it('moves his ears sideways, and nothing below them', () => {
    const points = moved(1, 0);

    expect(points.length).toBeGreaterThan(0);
    expect(points.every((i) => i % 2 === 0 && STANDING[i + 1] < 190)).toBe(true);
  });

  it('closes only his eye', () => {
    expect(moved(0, 1).every((i) => i % 2 === 1)).toBe(true);
    expect(moved(0, 1).length).toBeLessThanOrEqual(7);
  });
});
