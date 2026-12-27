import { sveltePreprocess } from 'svelte-preprocess';

export default {
  preprocess: [sveltePreprocess({ scss: { includePaths: ['src', 'src/styles'] } })],
  compilerOptions: {
    // Shorter scope classes than svelte-1a2b3c; they appear on every styled element.
    cssHash: ({ hash, css }) => `s${hash(css)}`,
  },
};
