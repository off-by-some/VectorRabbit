import { pickFile } from '$lib/components/primitives/behavior/pick-file';
import { notices } from '$lib/notices.svelte';
import { samplePicture, type SampleName } from '$lib/picture/samples';
import type { Kind } from '$lib/projects/types';
import { links, router } from '$lib/router.svelte';
import { Workspace } from './workspace.svelte';

/** The project that is open, if any, and the ways to open one. */
class Session {
  workspace = $state.raw<Workspace | null>(null);
  #turn = 0;

  #swap(workspace: Workspace | null) {
    this.workspace?.close();
    this.workspace = workspace;
  }

  start = async (file: File, kind?: Kind) => {
    const turn = ++this.#turn;
    try {
      const workspace = await Workspace.create(file, kind);
      if (turn !== this.#turn) return;
      this.#swap(workspace);
      router.go(links.work(workspace.id, 'trace'));
    } catch (error) {
      console.error(error);
      notices.show('That isn’t a picture this browser can open. Try a PNG, JPG or WebP.');
    }
  };
  choose = async () => {
    const file = await pickFile('image/*');
    if (file) await this.start(file);
  };
  trySample = async (name: SampleName) => {
    await this.start(await samplePicture(name), 'artwork');
  };

  /** Follows the address: opens the project it names, or closes the one that is open. */
  async follow(id: string | null) {
    if (this.workspace?.id === id) return;
    const turn = ++this.#turn;
    this.#swap(null);
    if (!id) return;
    const workspace = await Workspace.open(id).catch(() => null);
    if (turn !== this.#turn) return;
    if (workspace) this.workspace = workspace;
    else {
      notices.show('That project isn’t in this browser anymore');
      router.go(links.projects);
    }
  }
}

export const session = new Session();
