import type { Attachment } from 'svelte/attachments';

const FAR = 24;

/**
 * A finger swiped up or down, on something that doesn't scroll that way (see `touch-action`).
 * The button it started on isn't pressed.
 */
export const swipe =
  (onswipe: (way: 'up' | 'down') => void): Attachment<HTMLElement> =>
  (node) => {
    const stop = new AbortController();
    const { signal } = stop;
    let from: { x: number; y: number } | null = null;
    let swiped = false;

    node.addEventListener(
      'pointerdown',
      ({ pointerType, clientX: x, clientY: y }) => {
        from = pointerType === 'mouse' ? null : { x, y };
        swiped = false;
      },
      { signal },
    );
    node.addEventListener(
      'pointerup',
      ({ clientX, clientY }) => {
        if (!from) return;
        const [dx, dy] = [clientX - from.x, clientY - from.y];
        from = null;
        if (Math.abs(dy) < FAR || Math.abs(dy) < Math.abs(dx)) return;
        swiped = true;
        onswipe(dy < 0 ? 'up' : 'down');
      },
      { signal },
    );
    node.addEventListener('pointercancel', () => (from = null), { signal });
    node.addEventListener(
      'click',
      (event) => {
        if (!swiped) return;
        swiped = false;
        event.stopPropagation();
        event.preventDefault();
      },
      { signal, capture: true },
    );
    return () => stop.abort();
  };
