// The portfolio's rules, for a project without SvelteKit.
import { fileURLToPath } from 'node:url';

import { includeIgnoreFile } from '@eslint/compat';
import js from '@eslint/js';
import prettier from 'eslint-config-prettier';
import promise from 'eslint-plugin-promise';
import storybook from 'eslint-plugin-storybook';
import svelte from 'eslint-plugin-svelte';
import unusedImports from 'eslint-plugin-unused-imports';
import globals from 'globals';
import * as tseslint from 'typescript-eslint';

import svelteConfig from './svelte.config.js';

const typeAware = { projectService: true, tsconfigRootDir: import.meta.dirname };

export default tseslint.config(
  includeIgnoreFile(fileURLToPath(new URL('./.gitignore', import.meta.url))),
  // Carried over from the first version unchanged, with their own tests.
  { ignores: ['src/lib/editing/*.js', 'test/edit.test.mjs', 'test/palette.test.mjs'] },
  js.configs.recommended,
  {
    name: 'base',
    languageOptions: { globals: { ...globals.browser, ...globals.node } },
    plugins: { promise, 'unused-imports': unusedImports },
    rules: {
      ...promise.configs.recommended.rules,
      // Promises here are kept and awaited later, or handed to `void` on purpose.
      'promise/always-return': 'off',
      'promise/catch-or-return': 'off',
      'promise/param-names': 'off',
      'no-unused-vars': 'off',
      'unused-imports/no-unused-imports': 'error',
      'unused-imports/no-unused-vars': [
        'error',
        { argsIgnorePattern: '^_', varsIgnorePattern: '^_' },
      ],
    },
  },
  {
    name: 'typescript',
    files: ['src/**/*.ts', '.storybook/*.ts'],
    extends: [...tseslint.configs.strictTypeChecked, ...tseslint.configs.stylisticTypeChecked],
    languageOptions: { parserOptions: typeAware },
    rules: {
      'no-undef': 'off',
      '@typescript-eslint/no-confusing-void-expression': ['error', { ignoreArrowShorthand: true }],
      // `x!` marks what the browser guarantees, such as a 2D canvas context.
      '@typescript-eslint/no-non-null-assertion': 'off',
      '@typescript-eslint/no-unused-vars': 'off',
      '@typescript-eslint/restrict-template-expressions': ['error', { allowNumber: true }],
      '@typescript-eslint/consistent-type-imports': ['error', { prefer: 'type-imports' }],
    },
  },
  {
    name: 'svelte',
    files: ['**/*.svelte', '**/*.svelte.ts'],
    extends: [...svelte.configs.recommended, ...svelte.configs.prettier],
    languageOptions: {
      parserOptions: {
        ...typeAware,
        parser: tseslint.parser,
        extraFileExtensions: ['.svelte'],
        svelteConfig,
      },
    },
    rules: {
      'no-undef': 'off',
      'svelte/no-at-html-tags': 'error',
      'svelte/prefer-svelte-reactivity': 'off',
      // SvelteKit's `resolve()` doesn't apply: addresses here come from router.svelte.ts.
      'svelte/no-navigation-without-resolve': 'off',
    },
  },
  storybook.configs['flat/recommended'],
  prettier,
);
