import { render } from 'svelte/server';
import App from './App.svelte';

/** The landing page as HTML, run once by scripts/build.js. */
export const prerender = () => render(App).body;
