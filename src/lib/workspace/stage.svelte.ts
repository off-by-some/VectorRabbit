import type { Vector } from '$lib/picture/vector';
import { Camera, type Point } from './camera.svelte';
import type { Pick } from './editor.svelte';

/** What a step wants from the picture while it is on screen. All of it is optional. */
export interface StageBehavior {
  /** The traced picture. Without it, only the original shows. */
  vector?: Vector | null;
  /** Show the original up to `stage.split`, for comparing. */
  comparing?: boolean;
  /** Clicks and drags select. Otherwise, dragging moves the picture. */
  selecting?: boolean;
  /** The eyedropper is out. */
  sampling?: boolean;
  /** Drawn over the picture, in the traced picture's own units. `px` is one screen pixel. */
  overlay?: (pen: CanvasRenderingContext2D, px: number) => void;
  onpick?: (point: Point, how: Pick, again: boolean) => void;
  onbox?: (from: Point, to: Point, how: Pick) => void;
  onhover?: (point: Point | null) => void;
  onsample?: (hex: string) => void;
}

/**
 * An editor with the `page` to itself answers keys and the wheel wherever they land. One in a
 * `frame` on another page answers only its own.
 */
export type Place = 'page' | 'frame';

/**
 * The picture, shared by every step. It is mounted once and outlives them, so moving from
 * Trace to Edit to Export never redraws, resizes or recenters it: a step only says how the
 * picture should behave, and lays its own tools over it with <StageLayer>.
 */
export class Stage {
  readonly place: Place;

  constructor(place: Place = 'page') {
    this.place = place;
  }

  /** Whether a key is meant for the editor. */
  hears = ({ target }: KeyboardEvent) =>
    this.place === 'page' || !!this.camera.element?.parentElement?.contains(target as Node);

  readonly camera = new Camera();
  /** Where the original ends and the trace begins, 0 to 1 across the picture. */
  split = $state(0.5);
  behavior = $state.raw<StageBehavior>({});

  /** For the step on screen, from an effect: it takes over from the step before. */
  behave(behavior: StageBehavior) {
    this.behavior = behavior;
  }
}
