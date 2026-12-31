import githubMark from '@primer/octicons/build/svg/mark-github-24.svg?raw';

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
  // GitHub's own, from the icons it publishes.
  github: / d="([^"]+)"/.exec(githubMark)![1],
  group:
    'M3 7V5a2 2 0 0 1 2-2h2M17 3h2a2 2 0 0 1 2 2v2M21 17v2a2 2 0 0 1-2 2h-2M7 21H5a2 2 0 0 1-2-2v-2M7 7h6v5H7zM11 12v5h6v-6h-4',
  hand: 'M8 12V6a1.5 1.5 0 0 1 3 0v5M11 11V4.5a1.5 1.5 0 0 1 3 0V11M14 11V6a1.5 1.5 0 0 1 3 0v8c0 4-2.3 6.5-5.5 6.5-2.7 0-4-1.2-5.3-3.5L4 13.2a1.5 1.5 0 0 1 2.5-1.6L8 13.5',
  minus: 'M5 12h14',
  more: 'M4 12a1 1 0 1 0 2 0a1 1 0 1 0-2 0M11 12a1 1 0 1 0 2 0a1 1 0 1 0-2 0M18 12a1 1 0 1 0 2 0a1 1 0 1 0-2 0',
  // A picture with a rabbit's ears. The ears stand above the middle, so the frame lines up with words.
  picture:
    'M7.14 6.74C5.97 4.85 5.43 3.13 5.61 1.25C5.7 0.16 6.51 -0.29 7.41 0.35C9.48 1.7 10.83 4.04 11.1 6.74ZM12.9 6.74C13.17 4.04 14.52 1.7 16.59 0.35C17.49 -0.29 18.3 0.16 18.39 1.25C18.57 3.13 18.03 4.85 16.86 6.74ZM6.6 4.94H17.4A3.6 3.6 0 0 1 21 8.54V17.54A3.6 3.6 0 0 1 17.4 21.13H6.6A3.6 3.6 0 0 1 3 17.54V8.54A3.6 3.6 0 0 1 6.6 4.94ZM5.34 16.09V16.99A1.8 1.8 0 0 0 7.14 18.79H16.86A1.8 1.8 0 0 0 18.66 16.99V16.19L16.41 13.94C15.69 13.21 14.79 13.21 14.07 13.94L13.17 14.84L11.01 12.68C10.29 11.96 9.39 11.96 8.67 12.68ZM13.89 9.62a1.71 1.71 0 1 0 3.42 0a1.71 1.71 0 1 0 -3.42 0Z',
  plus: 'M12 5v14M5 12h14',
  into: 'M4 12h15M13 6l6 6-6 6',
  raise: 'M7 14l5-5 5 5',
  redo: 'M16 5l4 4-4 4M20 9H10a5.5 5.5 0 0 0 0 11h3',
  upload: 'M12 16V5M6.5 9.5L12 4l5.5 5.5M4 20.5h16',
  swap: 'M4 8h16M16 4l4 4-4 4M20 16H4M8 12l-4 4 4 4',
  undo: 'M8 5L4 9l4 4M4 9h10a5.5 5.5 0 0 1 0 11h-3',
  ungroup: 'M4 4h8v7H4zM12 13h8v7h-8zM17 4h3v3M7 20H4v-3',
} as const;

export type IconName = keyof typeof ICONS;

/** These are filled in. The rest are drawn with a line. */
export const SOLID: ReadonlySet<IconName> = new Set<IconName>([
  'github',
  'picture',
  'step-trace',
  'step-edit',
  'step-export',
]);
