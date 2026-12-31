/** Follows a pointer from where it was pressed until it is let go, wherever it goes meanwhile. */
export function follow(
  down: PointerEvent,
  {
    onmove,
    onend,
  }: {
    onmove: (event: PointerEvent) => void;
    onend: (dropped: boolean, event: PointerEvent) => void;
  },
) {
  const element = down.currentTarget as HTMLElement;
  const stop = new AbortController();
  const { signal } = stop;
  const mine = (event: PointerEvent) => event.pointerId === down.pointerId;
  const end = (event: PointerEvent) => {
    if (!mine(event)) return;
    stop.abort();
    onend(event.type === 'pointerup', event);
  };
  element.setPointerCapture(down.pointerId);
  element.addEventListener('pointermove', (event) => mine(event) && onmove(event), { signal });
  element.addEventListener('pointerup', end, { signal });
  element.addEventListener('pointercancel', end, { signal });
}
