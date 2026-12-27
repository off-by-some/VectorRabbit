/** Runs `update` once per frame while anything on the page scrolls or resizes, and once now. */
export function onScroll(update: (time: number) => void) {
  const stop = new AbortController();
  const { signal } = stop;
  let frame = 0;
  const wake = () => {
    frame ||= requestAnimationFrame((time) => {
      frame = 0;
      update(time);
    });
  };
  addEventListener('scroll', wake, { capture: true, passive: true, signal });
  addEventListener('resize', wake, { signal });
  wake();
  return () => {
    stop.abort();
    cancelAnimationFrame(frame);
  };
}

/** Whether the visitor asked for less motion. */
export const calm = () => matchMedia('(prefers-reduced-motion: reduce)').matches;
