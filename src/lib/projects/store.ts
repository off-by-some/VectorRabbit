// Projects live in this browser, in IndexedDB. The original pictures are kept apart from
// the rest, so autosaving an edit never writes a large photo again.
import type { Project, ProjectCard } from './types';

const STORES = ['cards', 'projects', 'pictures'] as const;
type StoreName = (typeof STORES)[number];

let opening: Promise<IDBDatabase> | undefined;

function open() {
  opening ??= new Promise((resolve, reject) => {
    const request = indexedDB.open('vectorrabbit', 1);
    request.onupgradeneeded = () => {
      for (const name of STORES) request.result.createObjectStore(name);
    };
    request.onsuccess = () => {
      resolve(request.result);
    };
    request.onerror = () => {
      opening = undefined;
      reject(request.error!);
    };
  });
  return opening;
}

async function run<T>(
  mode: IDBTransactionMode,
  work: (store: (name: StoreName) => IDBObjectStore) => IDBRequest<T> | undefined,
): Promise<T | undefined> {
  const transaction = (await open()).transaction(STORES, mode);
  const request = work((name) => transaction.objectStore(name));
  return new Promise((resolve, reject) => {
    transaction.oncomplete = () => {
      resolve(request?.result);
    };
    transaction.onerror = transaction.onabort = () => {
      reject(transaction.error!);
    };
  });
}

/** Short, random, and safe in an address. Works over plain http, unlike randomUUID. */
export const newId = () =>
  Array.from(crypto.getRandomValues(new Uint8Array(6)), (byte) =>
    byte.toString(16).padStart(2, '0'),
  ).join('');

/** Newest first. */
export async function listCards() {
  const cards = await run<ProjectCard[]>('readonly', (store) => store('cards').getAll());
  return (cards ?? []).sort((a, b) => b.updated - a.updated);
}

export const loadProject = (id: string) =>
  run<Project | undefined>('readonly', (store) => store('projects').get(id));

export const loadPicture = (id: string) =>
  run<Blob | undefined>('readonly', (store) => store('pictures').get(id));

export const saveProject = (project: Project, card: ProjectCard, picture?: Blob) =>
  run('readwrite', (store) => {
    store('projects').put(project, project.id);
    store('cards').put(card, card.id);
    if (picture) store('pictures').put(picture, project.id);
    return undefined;
  });

/** Remembers the step to reopen at, without touching anything else. */
export const saveStep = (id: string, step: ProjectCard['step']) =>
  run('readwrite', (store) => {
    const cards = store('cards');
    const request = cards.get(id) as IDBRequest<ProjectCard | undefined>;
    request.onsuccess = () => {
      if (request.result) cards.put({ ...request.result, step }, id);
    };
    return undefined;
  });

export const deleteProject = (id: string) =>
  run('readwrite', (store) => {
    for (const name of STORES) store(name).delete(id);
    return undefined;
  });

/** Ask the browser not to clear this site's storage when space runs low. */
export async function keepStorage() {
  try {
    await navigator.storage.persist();
  } catch {
    // Missing on pages opened over plain http, where projects are still saved.
  }
}
