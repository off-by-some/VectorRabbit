import type { Point } from './camera.svelte';
import type { Pick } from './editor.svelte';

// What a press on a picture means, the same wherever shapes can be picked.

/** Moving less than this is still a click. */
export const CLICK = 6;
/** Two clicks closer in time than this are a double click. */
const TWICE = 320;
/** And closer than this in pixels. */
const NEAR = 28;

/** Tells the second click of a double from a first one. */
export function clickCounter() {
  let last = { time: 0, x: 0, y: 0 };
  return ({ timeStamp }: Event, { x, y }: Point) => {
    const again = timeStamp - last.time < TWICE && Math.hypot(x - last.x, y - last.y) < NEAR;
    last = { time: again ? 0 : timeStamp, x, y };
    return again;
  };
}

/**
 * What a click does to the selection. Fingers have no Shift key, so every tap adds or takes away.
 * A double tap goes into a group, as a double click does.
 */
export const howOf = (event: MouseEvent | KeyboardEvent, again = false): Pick => {
  if (event.altKey) return 'remove';
  const tap = 'pointerType' in event && event.pointerType === 'touch' && !again;
  return tap || event.shiftKey || event.metaKey || event.ctrlKey ? 'toggle' : 'replace';
};
