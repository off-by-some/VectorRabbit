import 'styles/foundations/index.scss';
import { hydrate, mount } from 'svelte';
import App from './App.svelte';

const target = document.getElementById('app')!;
const page = document.documentElement.classList;

if (target.childElementCount && !page.contains('resuming')) {
  hydrate(App, { target });
} else {
  target.replaceChildren();
  page.remove('resuming');
  mount(App, { target });
}
