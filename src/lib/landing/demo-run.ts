import { clamp } from '$lib/utils/format';
import { withHandleAt, type Place } from '$lib/editing/gradient';
import type { Step } from '$lib/projects/types';
import type { Point } from '$lib/workspace/camera.svelte';
import type { Stage } from '$lib/workspace/stage.svelte';
import type { Workspace } from '$lib/workspace/workspace.svelte';
import { PICKED, readRabbit, type Rabbit } from './pictures';

export interface Hand extends Point {
  pressed: boolean;
}

interface Cast {
  rabbit: Rabbit;
  workspace: Workspace;
  stage: Stage;
  /** What the editor is on. Buttons are looked for in here. */
  screen: HTMLElement;
  onstep: (step: Step) => void;
  onhand: (hand: Hand) => void;
}

const GLIDE = 700;
const ease = (t: number) => (t < 0.5 ? 2 * t * t : 1 - (2 - 2 * t) ** 2 / 2);

/**
 * Works an editor the way a visitor would, over and over, until it is stopped: compares, picks a
 * color, turns a gradient, groups a face. The hand is only for show. What it does goes through
 * the workspace itself, so the demo can do nothing that the editor can't.
 */
export function demoRun({ rabbit, workspace, stage, screen, onstep, onhand }: Cast) {
  let stopped = false;
  let at: Point = { x: screen.offsetWidth * 0.62, y: screen.offsetHeight * 0.72 };

  /** Goes no further once it is stopped: whatever waits on this is let go of. */
  const wait = (time: number) =>
    new Promise<void>((next) => {
      setTimeout(() => {
        if (!stopped) next();
      }, time);
    });
  const frames = async (time: number, draw: (part: number) => void) => {
    const start = performance.now();
    for (let part = 0; part < 1;) {
      await new Promise(requestAnimationFrame);
      if (stopped) await new Promise(() => undefined);
      part = clamp((performance.now() - start) / time, 0, 1);
      draw(ease(part));
    }
  };

  const show = (point: Point, pressed = false) => {
    at = point;
    onhand({ ...point, pressed });
  };
  const glide = (to: Point, time = GLIDE) => {
    const from = at;
    return frames(time, (part) =>
      show({ x: from.x + (to.x - from.x) * part, y: from.y + (to.y - from.y) * part }),
    );
  };
  async function press(then: () => void) {
    show(at, true);
    await wait(140);
    then();
    show(at);
    await wait(500);
  }

  /** The middle of something on the screen, in the screen's own pixels. */
  function middleOf(element: Element): Point {
    const box = element.getBoundingClientRect();
    const all = screen.getBoundingClientRect();
    const shown = all.width / screen.offsetWidth || 1;
    return {
      x: (box.left + box.width / 2 - all.left) / shown,
      y: (box.top + box.height / 2 - all.top) / shown,
    };
  }
  /** A place in the traced picture. */
  function onPicture([x, y]: Place): Point {
    const { camera } = stage;
    const { width } = workspace.vector!;
    const scale = (camera.picture.width * camera.scale) / width;
    const corner = middleOf(camera.element!);
    return {
      x: corner.x - camera.stage.width / 2 + camera.x + x * scale,
      y: corner.y - camera.stage.height / 2 + camera.y + y * scale,
    };
  }
  /** Presses a button if it is there, and does what it would. */
  async function use(button: string, then: () => void) {
    const found = [...screen.querySelectorAll('button')].find(
      (one) => (one.ariaLabel ?? one.textContent.trim()) === button && one.offsetWidth,
    );
    if (found) await glide(middleOf(found));
    await press(then);
  }
  const turnTo = (name: string, step: Step) => use(name, () => onstep(step));

  const { names } = readRabbit(rabbit);
  const shapesNamed = (wanted: readonly string[]) =>
    workspace.editor!.state.shapes.filter(({ d }) => wanted.includes(names.get(d)!));
  /** Picks a shape, unless the visitor left it out. */
  const pick = async (name: string) => {
    const shape = shapesNamed([name]).at(0);
    if (!shape) return false;
    const [left, top, right, bottom] = shape.box;
    await glide(onPicture([(left + right) / 2, (top + bottom) / 2]));
    await press(() => workspace.editor!.select([shape]));
    return true;
  };

  async function compare() {
    const line = () => {
      const { camera } = stage;
      const corner = middleOf(camera.element!);
      return {
        x:
          corner.x -
          camera.stage.width / 2 +
          camera.x +
          stage.split * camera.picture.width * camera.scale,
        y: corner.y,
      };
    };
    await glide(line());
    for (const to of [0.2, 0.8, 0.5]) {
      const from = stage.split;
      await frames(1100, (part) => {
        stage.split = from + (to - from) * part;
        show(line(), true);
      });
    }
    show(at);
    await wait(500);
  }

  async function edit() {
    const editor = workspace.editor!;
    if (await pick('Forehead')) {
      // Another color than it has.
      const other = editor.inks.findLastIndex(
        ({ gradient, paint }) => !gradient && editor.colorOf({ paint }) !== editor.color,
      );
      if (other >= 0) {
        await glide(middleOf(screen.querySelectorAll('.swatch-grid button')[other]));
        await press(() => editor.use(editor.inks[other]));
      }
    }

    const { gradient } = (await pick('Inner left ear')) ? editor : { gradient: null };
    if (gradient) {
      const last = gradient.stops.length - 1;
      const [x, y] = gradient.to;
      await glide(onPicture([x, y]));
      editor.pickStop(last);
      await frames(1300, (part) => {
        const place: Place = [x - 130 * part, y - 260 * part];
        editor.tryGradient(withHandleAt(gradient, last, place));
        show(onPicture(place), true);
      });
      editor.settle();
      show(at);
      await wait(700);
    }

    // The forehead changed color, and is no less of a face for it.
    const face = shapesNamed(PICKED.group);
    editor.select(face);
    await wait(500);
    await use('Group', () => {
      editor.group();
      const made = editor.state.groups.at(0);
      if (made) editor.rename(made, 'Face');
    });
    await wait(900);
  }

  async function play() {
    for (;;) {
      if (workspace.editor) workspace.discardEdits();
      stage.split = 0.5;
      onstep('trace');
      await wait(900);
      await compare();
      await turnTo('Edit', 'edit');
      await wait(400);
      await edit();
      await turnTo('Export', 'export');
      await wait(2200);
      await turnTo('Trace', 'trace');
    }
  }

  void play();
  return () => {
    stopped = true;
  };
}
