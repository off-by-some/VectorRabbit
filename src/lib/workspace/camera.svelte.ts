import { clamp } from '$lib/utils/format';
import { prefersCalm } from '$lib/utils/platform';

export interface Point {
  x: number;
  y: number;
}
export interface Insets {
  top: number;
  right: number;
  bottom: number;
  left: number;
}

const MOST_ZOOM = 32;

/** Where the picture sits in the stage, in CSS pixels. */
export class Camera {
  /** CSS pixels per picture pixel. */
  scale = $state(1);
  x = $state(0);
  y = $state(0);
  stage = $state.raw({ width: 0, height: 0 });
  /** The stage on the page. */
  element: HTMLElement | null = null;
  picture = $state.raw({ width: 1, height: 1 });
  insets = $state.raw<Insets>({ top: 0, right: 0, bottom: 0, left: 0 });

  /** The scale at which the whole picture shows, clear of the tools around it. */
  readonly fitScale = $derived.by(() => {
    const { stage, insets, picture } = this;
    return Math.max(
      0.001,
      Math.min(
        (stage.width - insets.left - insets.right) / picture.width,
        (stage.height - insets.top - insets.bottom) / picture.height,
      ),
    );
  });
  readonly fits = $derived(this.scale <= this.fitScale * 1.001);
  readonly left = $derived(Math.max(0, this.x));
  readonly top = $derived(Math.max(0, this.y));
  readonly right = $derived(Math.min(this.stage.width, this.x + this.picture.width * this.scale));
  readonly bottom = $derived(
    Math.min(this.stage.height, this.y + this.picture.height * this.scale),
  );

  #glide = 0;

  /**
   * Where on the stage a pointer is. The stage can be shown smaller than it is laid out, as on
   * the landing page's laptop, so a pixel on the screen may be several here.
   */
  placeOf({ clientX, clientY }: { clientX: number; clientY: number }): Point {
    const box = this.element!.getBoundingClientRect();
    const shown = box.width / this.stage.width || 1;
    return { x: (clientX - box.left) / shown, y: (clientY - box.top) / shown };
  }

  /** The stage, the picture or the room around it changed. */
  resize(stage: Camera['stage'], picture: Camera['picture'], insets: Insets) {
    const refit = this.fits || !this.stage.width || picture !== this.picture;
    const middle = this.toPicture({ x: this.stage.width / 2, y: this.stage.height / 2 });
    this.stage = stage;
    this.picture = picture;
    this.insets = insets;
    if (refit) this.scale = this.fitScale;
    else {
      this.scale = Math.max(this.scale, this.fitScale);
      this.x = stage.width / 2 - middle.x * this.scale;
      this.y = stage.height / 2 - middle.y * this.scale;
    }
    this.#settle();
  }

  toPicture(point: Point): Point {
    return { x: (point.x - this.x) / this.scale, y: (point.y - this.y) / this.scale };
  }

  /** Small pictures stay centred; large ones keep their edges within reach. */
  #settle() {
    const place = (at: number, room: number, before: number, after: number, size: number) => {
      const free = room - before - after;
      return size <= free ? before + (free - size) / 2 : clamp(at, room - after - size, before);
    };
    const { stage, insets, picture, scale } = this;
    this.x = place(this.x, stage.width, insets.left, insets.right, picture.width * scale);
    this.y = place(this.y, stage.height, insets.top, insets.bottom, picture.height * scale);
  }

  pan(dx: number, dy: number) {
    this.x += dx;
    this.y += dy;
    this.#settle();
  }

  #limit(scale: number) {
    return clamp(scale, this.fitScale, Math.max(MOST_ZOOM, this.fitScale * 4));
  }

  zoomTo(scale: number, at: Point = { x: this.stage.width / 2, y: this.stage.height / 2 }) {
    const next = this.#limit(scale);
    const by = next / this.scale;
    this.x = at.x - (at.x - this.x) * by;
    this.y = at.y - (at.y - this.y) * by;
    this.scale = next;
    this.#settle();
  }

  halt() {
    cancelAnimationFrame(this.#glide);
  }

  /** Buttons, keys and double taps ease; gestures follow the hand through `zoomTo`. */
  glideTo(scale: number, at?: Point) {
    this.halt();
    const from = this.scale;
    const to = this.#limit(scale);
    if (prefersCalm()) {
      this.zoomTo(to, at);
      return;
    }
    const began = performance.now();
    const tick = (now: number) => {
      const part = clamp((now - began) / 220, 0, 1);
      this.zoomTo(from * (to / from) ** (1 - (1 - part) ** 3), at);
      if (part < 1) this.#glide = requestAnimationFrame(tick);
    };
    this.#glide = requestAnimationFrame(tick);
  }

  zoomBy = (factor: number) => {
    this.glideTo(this.scale * factor);
  };
  fit = () => {
    this.glideTo(this.fitScale);
  };
}
