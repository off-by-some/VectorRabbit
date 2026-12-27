import type { StorybookConfig } from '@storybook/svelte-vite';
import { artSprite } from '../scripts/art.js';

const config: StorybookConfig = {
  stories: ['../src/stories/**/*.stories.svelte'],
  addons: ['@storybook/addon-svelte-csf', '@storybook/addon-docs'],
  framework: { name: '@storybook/svelte-vite', options: {} },
  // The drawings components point to live in the page, so the preview needs them too.
  previewBody: async (body) => `${await artSprite()}${body ?? ''}`,
};

export default config;
