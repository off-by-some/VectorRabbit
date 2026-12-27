export const isMac =
  typeof navigator !== 'undefined' && /Mac|iP(hone|ad)/.test(navigator.userAgent);
export const isTouch = typeof matchMedia !== 'undefined' && matchMedia('(pointer: coarse)').matches;
export const prefersCalm = () => matchMedia('(prefers-reduced-motion: reduce)').matches;

const NAMES: Record<string, string> = isMac
  ? { Mod: '⌘', Shift: '⇧', Delete: '⌫' }
  : { Mod: 'Ctrl+', Shift: 'Shift+' };

/** "Shift Mod G" -> "⇧⌘G" on a Mac, "Shift+Ctrl+G" elsewhere */
export const keysText = (keys: string) =>
  keys
    .split(' ')
    .map((key) => NAMES[key] ?? key)
    .join('');
