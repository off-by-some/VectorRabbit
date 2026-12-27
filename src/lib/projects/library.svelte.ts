import { download } from '$lib/picture/export';
import { pickFile } from '$lib/components/primitives/behavior/pick-file';
import { notices } from '$lib/notices.svelte';
import { plural } from '$lib/utils/format';
import { makeBackup, restoreBackup } from './backup';
import { deleteProject, listCards, loadPicture, loadProject, newId, saveProject } from './store';
import type { ProjectCard } from './types';

/** The shelf of saved projects. */
class Library {
  cards = $state.raw<ProjectCard[]>([]);
  loaded = $state(false);

  async refresh() {
    try {
      this.cards = await listCards();
    } catch {
      this.cards = []; // Private windows can refuse storage.
    }
    this.loaded = true;
  }

  async #copyOf(card: ProjectCard) {
    const [project, picture] = await Promise.all([loadProject(card.id), loadPicture(card.id)]);
    return project && picture ? { project, picture } : null;
  }

  async remove(card: ProjectCard) {
    const copy = await this.#copyOf(card);
    await deleteProject(card.id);
    await this.refresh();
    const undo = async () => {
      if (!copy) return;
      await saveProject(copy.project, card, copy.picture);
      await this.refresh();
      notices.clear();
    };
    notices.show(`${card.name} is deleted`, { label: 'Undo', run: () => void undo() });
  }

  async duplicate(card: ProjectCard) {
    const copy = await this.#copyOf(card);
    if (!copy) return;
    const same = {
      id: newId(),
      name: `${card.name} copy`,
      updated: Date.now(),
    };
    await saveProject({ ...copy.project, ...same }, { ...card, ...same }, copy.picture);
    await this.refresh();
  }

  backUp = async () => {
    download(await makeBackup(), 'vectorrabbit-backup.json');
    notices.show(`${plural(this.cards.length, 'project')} backed up to your downloads`);
  };

  restore = async () => {
    const file = await pickFile('.json,application/json');
    if (!file) return;
    try {
      const count = await restoreBackup(file);
      await this.refresh();
      notices.show(
        count ? `${plural(count, 'project')} restored` : 'You already have all of these',
      );
    } catch {
      notices.show('That file isn’t a VectorRabbit backup');
    }
  };
}

export const library = new Library();
