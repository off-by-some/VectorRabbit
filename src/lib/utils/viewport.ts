import { MediaQuery } from 'svelte/reactivity';
import environments from 'styles/environments.module.scss';

/**
 * For the few places that need different markup and not just different tokens. The query
 * itself is in styles/_environments.scss.
 */
export const roomy = new MediaQuery(environments.roomy, true);
/** Controls are beside the picture, and not under it. */
export const wide = new MediaQuery(environments.wide, true);

/** How wide the stage must be for more than the tools above it, in CSS pixels. */
export const snug = () =>
  parseFloat(environments.snug) * parseFloat(getComputedStyle(document.documentElement).fontSize);
