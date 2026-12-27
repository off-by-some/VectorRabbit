import { calm, onScroll } from '$lib/components/primitives/behavior/on-scroll';
import { clamp } from '$lib/utils/format';
import { ease, furOf, SIZE, STANDING, stride, trimOf } from './gait';

/** Drawn 400 units wide, like the rooms. Outside these he is in the tunnels. */
const OUT = { left: -110, right: 510 };
const SCALE = 0.178;
const FLOOR = 224;

class Room {
  x = OUT.left;
  goal = OUT.left;
  face = 1;
  step = 0;
  /** From standing at 0 to running at 1. */
  mix = 0;
  readonly bunny: SVGElement;
  readonly coats: SVGElement[];

  constructor(
    readonly item: HTMLElement,
    /** Where he stands in it. */
    readonly spot: number,
  ) {
    this.bunny = item.querySelector('[data-bunny]')!;
    this.coats = [...this.bunny.children] as SVGElement[];
  }

  /** False once there is nothing left to move. */
  move(passed: number) {
    const gap = this.goal - this.x;
    const far = Math.abs(gap);
    const go = Math.sign(gap) * Math.min(far, passed * clamp(far * 7, 90, 560));
    const running = far > 1;
    this.x += go;
    this.mix = clamp(this.mix + (running ? passed / 0.08 : -passed / 0.2), 0, 1);
    this.step = (this.step + Math.min(Math.abs(go) / 130, passed * 3.4)) % 1;
    this.draw();
    return running || this.mix > 0;
  }

  private draw() {
    const away = this.x < OUT.left + 10 || this.x > OUT.right - 10;
    this.bunny.setAttribute('visibility', away ? 'hidden' : 'visible');
    if (away) return;
    const legs = stride(this.step);
    const part = ease(this.mix);
    const pose = STANDING.map((value, k) => value + (legs[k] - value) * part);
    const fur = furOf(pose);
    const [halo, coat, trim] = this.coats;
    halo.setAttribute('d', fur);
    coat.setAttribute('d', fur);
    trim.setAttribute('d', trimOf(pose));
    this.bunny.setAttribute(
      'transform',
      `translate(${this.x.toFixed(1)} ${FLOOR - SIZE.ground * SCALE}) ` +
        `scale(${SCALE * this.face} ${SCALE}) translate(${-SIZE.middle} 0)`,
    );
  }
}

/**
 * The rabbit under the road. He runs to the room you point at or tap, and comes along when you
 * scroll, leaving by the door that leads there.
 */
export function burrowRun(items: HTMLElement[], spots: number[]) {
  const still = calm();
  const stop = new AbortController();
  const { signal } = stop;
  const rooms = items.map((item, i) => new Room(item, spots[i]));
  let where: number | undefined;
  let frame = 0;
  let last = 0;

  const run = (time: number) => {
    const passed = clamp((time - last) / 1000, 0.001, 0.05);
    last = time;
    const busy = rooms.map((room) => room.move(passed)).some(Boolean);
    frame = busy ? requestAnimationFrame(run) : 0;
  };

  function visit(to: number) {
    if (to === where) return;
    const from = where;
    where = to;
    // With three to a row, the way down is along the top, round the right-hand side and back
    // along the bottom. Otherwise it is from left to right.
    const loop = items[2].offsetTop === items[4].offsetTop;
    const order = (room: number) => (loop ? [0, 1, 4, 3, 2][room] : room);
    const down = from === undefined || order(to) > order(from);
    const rightward = (room: number) => (loop && room > 1 ? !down : down);

    if (from !== undefined) {
      rooms[from].goal = rightward(from) ? OUT.right : OUT.left;
      rooms[from].face = rightward(from) ? 1 : -1;
      if (still) rooms[from].x = rooms[from].goal;
    }
    const room = rooms[to];
    if (still) room.x = room.spot;
    else if (room.x < OUT.left + 10 || room.x > OUT.right - 10) {
      room.x = rightward(to) ? OUT.left : OUT.right;
    }
    room.goal = room.spot;
    room.face = room.goal >= room.x ? 1 : -1;
    if (frame) return;
    last = performance.now();
    frame = requestAnimationFrame(run);
  }

  rooms.forEach(({ item }, i) => {
    item.addEventListener(
      'pointerenter',
      (event) => {
        if (event.pointerType === 'mouse') visit(i);
      },
      { signal },
    );
    item.addEventListener('click', () => visit(i), { signal });
  });

  // He is always in a room you can see: in one column the nearest to the middle, and otherwise
  // the one he is in until it leaves.
  const stopFollowing = onScroll(() => {
    const boxes = items.map((item) => item.querySelector('svg')!.getBoundingClientRect());
    const off = boxes.map((box) => Math.abs(box.top + box.height / 2 - innerHeight / 2));
    const seen = (i: number) => off[i] < innerHeight * 0.38;
    const column = boxes.every((box) => Math.abs(box.left - boxes[0].left) < 4);
    if (where !== undefined && !column && seen(where)) return;
    let best = -1;
    off.forEach((distance, i) => {
      if (seen(i) && (best < 0 || distance < off[best] - 4)) best = i;
    });
    if (best >= 0) visit(best);
  });

  return () => {
    stop.abort();
    stopFollowing();
    cancelAnimationFrame(frame);
  };
}
