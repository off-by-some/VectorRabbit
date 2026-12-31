import { fromHex, MAX_COLORS, MIN_COLORS, missingColor } from '$lib/editing/palette.js';
import { trace } from '$lib/engine/trace';
import { edgeColor, makeCanvas, readPicture, type Picture } from '$lib/picture/picture';
import { makeVector, type Vector } from '$lib/picture/vector';
import {
  keepStorage,
  loadPicture,
  loadProject,
  newId,
  saveProject,
  saveStep,
} from '$lib/projects/store';
import type {
  Kind,
  PaletteColor,
  Project,
  Quality,
  Step,
  TraceSettings,
} from '$lib/projects/types';
import { withoutExtension } from '$lib/utils/format';
import { isTouch } from '$lib/utils/platform';
import { Editor } from './editor.svelte';

export type { PaletteColor, Quality, Step };

const PIXELS: Record<Quality, number> = { quick: 1e6, balanced: 4e6, best: 8e6 };
const BITMAP_SIDE = isTouch ? 2048 : 3000;
const COVER_WIDTH = 480;
const FIRST_COUNT = 6;

const sameColors = (a: PaletteColor[], b: string[] = []) =>
  a.length === b.length && a.every((color, i) => color.hex === b[i] && color.alpha === 1);
const solid = (hexes: string[]): PaletteColor[] => hexes.map((hex) => ({ hex, alpha: 1 }));

/** One open project: its picture, how it is traced, and the changes made to it. */
export class Workspace {
  readonly id: string;
  readonly picture: Picture;
  name = $state('');
  settings = $state.raw<TraceSettings>({
    mode: 'every',
    palette: [],
    detail: 0,
    quality: 'balanced',
  });
  /** The palette color being edited. */
  chosen = $state(0);
  /** The last trace, before any edits. */
  traced = $state.raw<Vector | null>(null);
  editor = $state.raw<Editor | null>(null);
  progress = $state.raw<{ label: string; part: number } | null>(null);
  problem = $state('');
  saved = $state<'saved' | 'saving' | 'failed'>('saving');

  /** What is on screen: the trace, with its edits. */
  readonly vector = $derived.by<Vector | null>(() => {
    const { traced, editor, picture } = this;
    if (!traced || !editor?.changed) return traced;
    const { visible, state } = editor;
    const opaque = traced.opaque && !state.cut && visible.shapes.length === state.shapes.length;
    const about = { opaque, limited: traced.limited, shapes: visible.shapes.length };
    return makeVector(editor.svg, about, picture, BITMAP_SIDE);
  });
  readonly ready = $derived(!!this.traced && !this.progress);
  readonly kind = $derived.by<Kind>(() => this.settings.kind ?? this.picture.kind);

  /** Whether it is one of the visitor's projects. */
  #kept = true;
  #created = Date.now();
  #step: Step = 'trace';
  #tracedWith = '';
  #labels: { key: string; data: Uint8Array } | null = null;
  /** The last trace with every shade, so switching back is instant. */
  #every: { key: string; vector: Vector } | null = null;
  #past: TraceSettings[] = [];
  #future: TraceSettings[] = [];
  #mixing = false;
  #job: AbortController | null = null;
  #soon = 0;
  #saveSoon = 0;
  #saving: Promise<unknown> = Promise.resolve();
  #newPicture: Blob | undefined;

  private constructor(id: string, picture: Picture) {
    this.id = id;
    this.picture = picture;
  }

  /** Opens a new picture. Its kind is a guess, unless we know better. */
  static async create(file: File, kind?: Kind) {
    const picture = await readPicture(file);
    const workspace = new Workspace(newId(), picture);
    workspace.name = withoutExtension(file.name) || 'Picture';
    workspace.settings = { ...workspace.settings, palette: workspace.#suggest(FIRST_COUNT) };
    if (kind && kind !== picture.kind) workspace.settings.kind = kind;
    workspace.#newPicture = file;
    void keepStorage();
    await workspace.save();
    void workspace.trace();
    return workspace;
  }

  /** One to play with: already traced, and never saved. */
  static async sample(name: string, original: Blob, svg: string) {
    const picture = await readPicture(original);
    // What is around it is the page it is shown on, and not a hole in the picture.
    const workspace = new Workspace(newId(), { ...picture, opaque: true });
    workspace.#kept = false;
    workspace.name = name;
    workspace.traced = workspace.#vector(
      svg,
      workspace.settings,
      svg.split('<path fill').length - 1,
    );
    workspace.#tracedWith = JSON.stringify(workspace.settings);
    workspace.saved = 'saved';
    return workspace;
  }

  static async open(id: string) {
    const [project, blob] = await Promise.all([loadProject(id), loadPicture(id)]);
    if (!project || !blob) return null;
    const workspace = new Workspace(id, await readPicture(blob));
    workspace.name = project.name;
    workspace.settings = project.settings;
    workspace.#created = project.created;
    workspace.#tracedWith = project.traced;
    workspace.saved = 'saved';
    if (project.svg) {
      workspace.traced = workspace.#vector(project.svg, project.settings, project.shapes);
      if (project.edits) workspace.#startEditor(project.edits);
    }
    if (!project.svg || (!project.edits && project.traced !== JSON.stringify(project.settings))) {
      void workspace.trace();
    }
    return workspace;
  }

  close() {
    this.stop();
    if (this.#saveSoon) void this.save();
  }

  /* ------------------------------------------------------------ tracing */

  #vector(svg: string, settings: TraceSettings, shapes: number) {
    const limited = settings.mode === 'palette';
    const opaque =
      this.picture.opaque && (!limited || settings.palette.every((c) => c.alpha === 1));
    return makeVector(svg, { opaque, limited, shapes }, this.picture, BITMAP_SIDE);
  }

  async trace() {
    this.stop();
    const job = (this.#job = new AbortController());
    const { settings, picture, kind } = this;
    const key = `${settings.detail} ${settings.quality} ${kind}`;
    const limited = settings.mode === 'palette';
    this.problem = '';

    if (!limited && this.#every?.key === key) {
      this.#finish(this.#every.vector, settings);
      return;
    }

    this.progress = { label: 'Getting ready…', part: 0 };
    try {
      const { canvas } = picture;
      const { data } = canvas.getContext('2d')!.getImageData(0, 0, canvas.width, canvas.height);
      const result = await trace(
        {
          pixels: data,
          width: canvas.width,
          height: canvas.height,
          detail: 2 ** (settings.detail / 10),
          maxPixels: PIXELS[settings.quality],
          photo: kind === 'photo',
          palette: limited
            ? Uint8Array.from(
                settings.palette.flatMap((c) => [...fromHex(c.hex), Math.round(c.alpha * 255)]),
              )
            : null,
          labels: this.#labels?.key === key ? this.#labels.data : null,
        },
        job.signal,
        (label, part) => {
          if (this.#job === job) this.progress = { label, part };
        },
      );
      if (this.#job !== job) return;
      if (result.labels) this.#labels = { key, data: result.labels };
      const shapes = result.svg.match(/<path fill=/g)?.length ?? 0;
      const vector = this.#vector(result.svg, settings, shapes);
      if (!limited) this.#every = { key, vector };
      this.#finish(vector, settings);
    } catch (error) {
      if (this.#job !== job) return;
      this.stop();
      console.error(error);
      this.problem =
        settings.quality === 'quick'
          ? 'This device ran out of memory. Try a smaller picture.'
          : 'This device ran out of memory. Choose Quick and try again.';
    }
  }

  #finish(vector: Vector, settings: TraceSettings) {
    this.#job = null;
    this.progress = null;
    this.traced = vector;
    this.editor = null;
    this.#tracedWith = JSON.stringify(settings);
    this.saveSoon();
  }

  stop() {
    clearTimeout(this.#soon);
    this.#job?.abort();
    this.#job = null;
    this.progress = null;
  }

  /** Stopped by hand, or never finished: the picture no longer matches the settings. */
  get stale() {
    return !this.progress && this.#tracedWith !== JSON.stringify(this.settings);
  }

  /* ----------------------------------------------------------- settings */

  #suggest(count: number) {
    const { palettes, colors } = this.picture;
    const best = palettes.reduce<string[] | undefined>(
      (a, b) => (a && Math.abs(a.length - count) <= Math.abs(b.length - count) ? a : b),
      undefined,
    );
    if (best) return solid(best);
    // A one-color picture suggests nothing.
    const only = missingColor(colors, ['#ffffff']);
    return solid([only, only === '#ffffff' ? '#000000' : '#ffffff']);
  }

  /** Changes a setting and traces again shortly after. A drag, or quick taps, count as one. */
  set(change: Partial<TraceSettings>, { wait = 350, mixing = false } = {}) {
    if (!this.#mixing) {
      this.#past.push(this.settings);
      this.#future = [];
    }
    this.#mixing = mixing;
    this.settings = { ...this.settings, ...change };
    this.stop();
    if (mixing) return;
    this.#soon = window.setTimeout(() => void this.trace(), wait);
    this.progress = { label: 'Getting ready…', part: 0 };
  }

  /** Agreeing with the guess leaves nothing to remember. */
  setKind(kind: Kind) {
    this.set({ kind: kind === this.picture.kind ? undefined : kind }, { wait: 0 });
  }

  #travel(from: TraceSettings[], to: TraceSettings[]) {
    const next = from.pop();
    if (!next) return;
    to.push(this.settings);
    this.settings = next;
    this.chosen = Math.min(this.chosen, next.palette.length - 1);
    void this.trace();
  }
  undoSetting = () => {
    this.#travel(this.#past, this.#future);
  };
  redoSetting = () => {
    this.#travel(this.#future, this.#past);
  };

  /** One color more or fewer: the next suggestion, unless the palette was changed by hand. */
  stepColors(by: -1 | 1) {
    const { palette } = this.settings;
    const { palettes, colors } = this.picture;
    const at = palettes.findIndex((suggested) => sameColors(palette, suggested));
    const next = at >= 0 ? palettes[at + by] : undefined;
    if (next) {
      this.chosen = Math.min(this.chosen, next.length - 1);
      this.set({ palette: solid(next) });
    } else if (by > 0)
      this.addColor(
        missingColor(
          colors,
          palette.map((color) => color.hex),
        ),
      );
    else this.removeColor(palette.length - 1);
  }
  addColor(hex: string) {
    const { palette } = this.settings;
    if (palette.length >= MAX_COLORS) return;
    this.chosen = palette.length;
    this.set({ palette: [...palette, { hex, alpha: 1 }] });
  }
  removeColor(at: number) {
    const { palette } = this.settings;
    if (palette.length <= MIN_COLORS) return;
    this.chosen = Math.min(this.chosen, palette.length - 2);
    this.set({ palette: palette.toSpliced(at, 1) });
  }
  setColor(change: Partial<PaletteColor>, mixing = false) {
    const { palette } = this.settings;
    const next = palette.with(this.chosen, { ...palette[this.chosen], ...change });
    this.set({ palette: next }, { mixing });
  }

  /* ------------------------------------------------------------ editing */

  #startEditor(edits: Project['edits']) {
    const { mode, palette } = this.settings;
    const chosen = mode === 'palette' ? palette.map((color) => color.hex) : null;
    this.editor = new Editor(this.traced!.svg, edits, chosen, () => {
      this.saveSoon();
    });
    if (this.traced!.limited) this.editor.reach = 0;
  }
  edit() {
    if (this.traced && !this.editor) this.#startEditor(null);
  }
  /** Back to the untouched trace. */
  discardEdits() {
    this.editor = null;
    this.saveSoon();
  }

  /* ------------------------------------------------------------- saving */

  rename(name: string) {
    this.name = name.trim() || this.name;
    this.saveSoon();
  }
  /** Remembers where to reopen. Nothing about the project changed, so nobody needs telling. */
  visit(step: Step) {
    if (step === this.#step || !this.#kept) return;
    this.#step = step;
    this.#saving = this.#saving.then(() => saveStep(this.id, step)).catch(() => undefined);
  }

  saveSoon() {
    if (!this.#kept) return;
    this.saved = 'saving';
    clearTimeout(this.#saveSoon);
    this.#saveSoon = window.setTimeout(() => void this.save(), 500);
  }

  async save() {
    if (!this.#kept) return;
    clearTimeout(this.#saveSoon);
    this.#saveSoon = 0;
    this.saved = 'saving';
    // One at a time, so an older save never lands on a newer one.
    this.#saving = this.#saving.then(() => this.#write());
    await this.#saving;
  }

  async #write() {
    const { id, name, picture, traced, vector, editor } = this;
    const updated = Date.now();
    try {
      const source = vector?.bitmap ?? picture.canvas;
      const cover = makeCanvas(COVER_WIDTH, (COVER_WIDTH * source.height) / source.width);
      cover.getContext('2d')!.drawImage(source, 0, 0, cover.width, cover.height);
      const blob = await new Promise<Blob | null>((done) => {
        cover.toBlob(done, 'image/webp', 0.85);
      });

      await saveProject(
        {
          id,
          name,
          created: this.#created,
          updated,
          settings: this.settings,
          traced: this.#tracedWith,
          svg: traced?.svg ?? null,
          shapes: traced?.shapes ?? 0,
          edits: editor?.changed ? { state: editor.state, added: editor.added } : null,
        },
        {
          id,
          name,
          updated,
          step: this.#step,
          cover: blob,
          color: edgeColor(cover),
          opaque: vector?.opaque ?? picture.opaque,
        },
        this.#newPicture,
      );
      this.#newPicture = undefined;
      if (!this.#saveSoon) this.saved = 'saved';
    } catch (error) {
      console.error(error);
      this.saved = 'failed';
    }
  }
}
