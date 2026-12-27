import { MediaQuery } from 'svelte/reactivity';
import environments from 'styles/environments.module.scss';

/**
 * For the few places that need different markup and not just different tokens. The query
 * itself is in styles/_environments.scss.
 */
export const roomy = new MediaQuery(environments.roomy, true);
