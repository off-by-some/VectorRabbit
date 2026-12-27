import { download } from '$lib/picture/export';
import {
  canJoin,
  canPart,
  countShapes,
  inside,
  join,
  nextUp,
  part,
  present,
  writeRabbit,
  type Unit,
} from './folders';
import { COATS, dress, EVERY_PIECE, mainColor, type Paint, type Piece } from './rabbit';

/** The path data of a drawing in face.svg, which is already on the page. */
function outline(key: string) {
  const name = key.replace('-inner', '');
  const drawing = document.getElementById(`face-${name}`)!;
  const paths = drawing.matches('path') ? [drawing] : drawing.querySelectorAll('path');
  return paths[key === name ? 0 : 1].getAttribute('d')!;
}

/** One rabbit, changed on the way down the landing page and taken home at the end. */
export class StoryRabbit {
  coat = $state(0);
  paint = $state.raw<Paint>({});
  gone = $state.raw<Piece[]>([]);
  /** The piece being recolored. */
  selected = $state<Piece>('ear-left');

  #units = $state.raw<Unit[]>([
    { name: 'Ears', kids: ['ear-left', 'ear-right'] },
    'head',
    'blaze',
    'muzzle',
    'mouth',
  ]);
  /** The pieces picked to be grouped. */
  chosen = $state.raw<Piece[]>(['head', 'blaze', 'muzzle', 'mouth']);
  /** The group shown open in the list. */
  open = $state<string | undefined>('Ears');

  readonly look = $derived(dress(COATS[this.coat], this.paint));
  readonly pieces = $derived(EVERY_PIECE.filter((piece) => !this.gone.includes(piece)));
  readonly units = $derived(present(this.#units, this.gone));
  readonly canJoin = $derived(canJoin(this));
  readonly canPart = $derived(canPart(this));
  readonly color = $derived(mainColor(this.look, this.selected));
  readonly count = $derived(
    this.units
      .filter((unit) => inside(unit).some((piece) => this.chosen.includes(piece)))
      .reduce((sum, unit) => sum + countShapes(unit, this.look), 0),
  );

  /** A new coat starts over with a whole rabbit. */
  wear(coat: number) {
    this.coat = coat;
    this.paint = {};
    this.gone = [];
  }
  recolor(color: string) {
    this.paint = { ...this.paint, [this.selected]: color };
    this.gone = this.gone.filter((piece) => piece !== this.selected);
  }
  readonly removed = $derived(this.gone.includes(this.selected));
  toggleRemoved = () => {
    const { selected } = this;
    this.gone = this.removed
      ? this.gone.filter((piece) => piece !== selected)
      : [...this.gone, selected];
  };

  /** Picks a piece, with the group it is in, or lets go of it. */
  choose(piece: Piece) {
    const unit = this.units.find((one) => inside(one).includes(piece));
    const mine = unit ? inside(unit) : [];
    const rest = this.chosen.filter((one) => !mine.includes(one));
    this.chosen = this.chosen.includes(piece) ? rest : [...rest, ...mine];
  }
  join = () => {
    const { units, made } = join({ units: this.#units, chosen: this.chosen });
    if (!made) return;
    this.#units = units;
    this.chosen = nextUp(this.units);
    this.open = made;
  };
  part = () => {
    const { units, chosen } = part({ units: this.#units, chosen: this.chosen });
    this.#units = units;
    this.chosen = chosen;
    this.open = units.flatMap((unit) => (typeof unit === 'string' ? [] : [unit.name]))[0];
  };

  save = () => {
    const svg = writeRabbit(this.units, this.look, outline);
    download(new Blob([svg], { type: 'image/svg+xml' }), 'my-rabbit.svg');
  };
}
