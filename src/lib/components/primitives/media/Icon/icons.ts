// One path each, on a 24 by 24 grid.
export const ICONS = {
  'step-trace': 'M3 12a9 9 0 1 0 18 0a9 9 0 1 0-18 0Z',
  'step-edit': 'M3.5 3.5h17v17h-17z',
  'step-export': 'M12 2.5L22 20.5H2z',
  bin: 'M5 7h14M10 4h4M7 7l1 13h8l1-13',
  caret: 'M9 6l6 6-6 6',
  check: 'M5 12.5l4.5 4.5L19 7',
  compare: 'M9 7l-5 5 5 5M15 7l5 5-5 5',
  copy: 'M9 9h11v11H9zM15 9V4H4v11h5',
  'cursor-color':
    'M4 20L14 10M14.5 3v3M14.5 14v3M8 9.5h3M18 9.5h3M10 5l1.5 1.5M19 5l-1.5 1.5M19 14l-1.5-1.5',
  'cursor-shape': 'M6 3.5l12.5 8.2-5.6 1.2-2.9 5.1z',
  down: 'M7 10l5 5 5-5',
  download: 'M12 4v11M6.5 10.5L12 16l5.5-5.5M4 20.5h16',
  eye: 'M2.5 12S6 5.5 12 5.5 21.5 12 21.5 12 18 18.5 12 18.5 2.5 12 2.5 12zM9.2 12a2.8 2.8 0 1 0 5.6 0a2.8 2.8 0 1 0-5.6 0Z',
  'eye-off':
    'M2.5 12S6 5.5 12 5.5 21.5 12 21.5 12 18 18.5 12 18.5 2.5 12 2.5 12zM9.2 12a2.8 2.8 0 1 0 5.6 0a2.8 2.8 0 1 0-5.6 0ZM4 4l16 16',
  eyedropper:
    'M13.5 6.5l4 4M4 20l1-4 8.5-8.5 3 3L8 19l-4 1zM15 5.5l1.6-1.6a2 2 0 0 1 2.8 0l.7.7a2 2 0 0 1 0 2.8L18.5 9',
  fit: 'M4 9V4h5M15 4h5v5M20 15v5h-5M9 20H4v-5',
  group:
    'M3 7V5a2 2 0 0 1 2-2h2M17 3h2a2 2 0 0 1 2 2v2M21 17v2a2 2 0 0 1-2 2h-2M7 21H5a2 2 0 0 1-2-2v-2M7 7h6v5H7zM11 12v5h6v-6h-4',
  hand: 'M8 12V6a1.5 1.5 0 0 1 3 0v5M11 11V4.5a1.5 1.5 0 0 1 3 0V11M14 11V6a1.5 1.5 0 0 1 3 0v8c0 4-2.3 6.5-5.5 6.5-2.7 0-4-1.2-5.3-3.5L4 13.2a1.5 1.5 0 0 1 2.5-1.6L8 13.5',
  minus: 'M5 12h14',
  more: 'M4 12a1 1 0 1 0 2 0a1 1 0 1 0-2 0M11 12a1 1 0 1 0 2 0a1 1 0 1 0-2 0M18 12a1 1 0 1 0 2 0a1 1 0 1 0-2 0',
  plus: 'M12 5v14M5 12h14',
  into: 'M4 12h15M13 6l6 6-6 6',
  raise: 'M7 14l5-5 5 5',
  redo: 'M16 5l4 4-4 4M20 9H10a5.5 5.5 0 0 0 0 11h3',
  upload: 'M12 16V5M6.5 9.5L12 4l5.5 5.5M4 20.5h16',
  swap: 'M4 8h16M16 4l4 4-4 4M20 16H4M8 12l-4 4 4 4',
  undo: 'M8 5L4 9l4 4M4 9h10a5.5 5.5 0 0 1 0 11h-3',
  ungroup: 'M4 4h8v7H4zM12 13h8v7h-8zM17 4h3v3M7 20H4v-3',
  up: 'M12 20V5M5 12l7-7 7 7',
} as const;

export type IconName = keyof typeof ICONS;
