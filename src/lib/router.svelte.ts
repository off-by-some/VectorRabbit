import type { Step } from './projects/types';

export type Route =
  { page: 'home' } | { page: 'projects' } | { page: 'work'; id: string; step: Step };

export const links = {
  home: '#/',
  projects: '#/projects',
  work: (id: string, step: Step) => `#/p/${id}/${step}`,
};

// One file, so pages are addresses after the #. Plain ones, like #features, are places on
// the landing page and stay the browser's business.
function read(hash: string): Route {
  if (hash === links.projects) return { page: 'projects' };
  const work = /^#\/p\/([\w-]+)(?:\/(trace|edit|export))?$/.exec(hash);
  if (work) return { page: 'work', id: work[1], step: (work[2] || 'trace') as Step };
  return { page: 'home' };
}

class Router {
  route = $state.raw<Route>({ page: 'home' });

  /** Call once, in the browser. */
  start() {
    const follow = () => {
      const from = this.route.page;
      this.route = read(location.hash);
      if (from !== this.route.page && location.hash.startsWith('#/')) scrollTo(0, 0);
    };
    follow();
    addEventListener('hashchange', follow);
    return () => {
      removeEventListener('hashchange', follow);
    };
  }

  go(link: string) {
    location.hash = link;
  }
}

export const router = new Router();
