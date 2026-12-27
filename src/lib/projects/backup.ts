// One file with every project in it, to keep somewhere safer than a browser.
import { loadPicture, loadProject, listCards, saveProject } from './store';
import type { Project, ProjectCard } from './types';

interface Entry {
  project: Project;
  card: Omit<ProjectCard, 'cover'> & { cover: string | null };
  picture: string;
}

const toText = (blob: Blob) =>
  new Promise<string>((resolve, reject) => {
    const reader = new FileReader();
    reader.onload = () => {
      resolve(reader.result as string);
    };
    reader.onerror = () => {
      reject(reader.error!);
    };
    reader.readAsDataURL(blob);
  });

function toBlob(text: string) {
  const [, type, data] = /^data:([^;,]*)[^,]*,(.*)$/s.exec(text)!;
  return new Blob([Uint8Array.from(atob(data), (letter) => letter.charCodeAt(0))], { type });
}

export async function makeBackup() {
  const entries: string[] = [];
  for (const card of await listCards()) {
    const [project, picture] = await Promise.all([loadProject(card.id), loadPicture(card.id)]);
    if (!project || !picture) continue;
    const cover = card.cover && (await toText(card.cover));
    const entry: Entry = { project, card: { ...card, cover }, picture: await toText(picture) };
    entries.push(JSON.stringify(entry));
  }
  return new Blob([`{"vectorrabbit":1,"projects":[${entries.join(',\n')}]}`], {
    type: 'application/json',
  });
}

/** Puts back every project in the file. Ones still here are kept if they are newer. */
export async function restoreBackup(file: Blob) {
  const { projects } = JSON.parse(await file.text()) as { projects: Entry[] };
  if (!Array.isArray(projects)) throw new Error('Not a backup');
  const here = new Map((await listCards()).map((card) => [card.id, card.updated]));

  let restored = 0;
  for (const { project, card, picture } of projects) {
    if ((here.get(project.id) ?? -1) >= project.updated) continue;
    const cover = card.cover ? toBlob(card.cover) : null;
    await saveProject(project, { ...card, cover }, toBlob(picture));
    restored++;
  }
  return restored;
}
