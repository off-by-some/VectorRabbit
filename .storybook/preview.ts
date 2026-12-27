import type { Preview } from '@storybook/svelte-vite';
import '../src/styles/foundations/index.scss';

const preview: Preview = {
  // Every theme in styles/foundations/_themes.scss belongs in this list.
  globalTypes: {
    theme: {
      description: 'Theme',
      toolbar: { title: 'Theme', icon: 'paintbrush', items: ['day', 'night'], dynamicTitle: true },
    },
  },
  initialGlobals: { theme: 'day' },
  decorators: [
    (story, { globals }) => {
      document.documentElement.dataset.theme = globals.theme as string;
      return story();
    },
  ],
  parameters: {
    layout: 'padded',
    controls: { exclude: ['children', /^on/] },
    options: {
      storySort: { order: ['Primitives', 'Site', ['Page', 'Landing', 'Projects', 'Workspace']] },
    },
  },
};

export default preview;
