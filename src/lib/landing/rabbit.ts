// The rabbit on the landing page: what it is made of and the coats it can wear.
// Its drawing is assets/art/face.svg. The colors belong to the rabbit and not to the theme,
// the way colors in a visitor's picture do.

export type Piece = 'ear-left' | 'ear-right' | 'head' | 'blaze' | 'muzzle' | 'mouth';
/** A color, by the name face.svg knows it by. */
export type Slot = 'fur' | 'trim' | 'eye' | 'blaze' | 'muzzle' | 'smile' | 'mouth';
export type Coat = { label: string } & Record<Slot, string>;
export type Paint = Partial<Record<Piece, string>>;
export type Look = Record<Piece, Partial<Record<Slot, string>>>;
/** left, top, right, bottom, in the drawing's units */
export type Box = [number, number, number, number];
/** right, down, and a turn in degrees */
export type Move = [number, number, number];

interface PieceInfo {
  name: string;
  /** The drawings in face.svg it is made of, back to front. */
  parts: string[];
  box: Box;
  /** Where it floats when the rabbit is taken apart, and when that starts, from 0 to 1. */
  apart: Move;
  leaves: number;
  /** Where it waits to be grouped. */
  waits: Move;
}

/** Back to front. */
export const PIECES: Record<Piece, PieceInfo> = {
  'ear-left': {
    name: 'Left ear',
    parts: ['ear-left'],
    box: [80, 186, 340, 600],
    apart: [-128, -44, -18],
    leaves: 0,
    waits: [-128, -60, -18],
  },
  'ear-right': {
    name: 'Right ear',
    parts: ['ear-right'],
    box: [370, 184, 632, 600],
    apart: [128, -44, 18],
    leaves: 0.06,
    waits: [128, -60, 18],
  },
  head: {
    name: 'Head',
    parts: ['head', 'eyes'],
    box: [124, 508, 588, 954],
    apart: [0, 40, 0],
    leaves: 0.24,
    waits: [0, 130, 0],
  },
  blaze: {
    name: 'Blaze',
    parts: ['blaze'],
    box: [230, 531, 480, 794],
    apart: [0, -104, 0],
    leaves: 0.16,
    waits: [0, 30, 0],
  },
  muzzle: {
    name: 'Muzzle',
    parts: ['muzzle', 'smile'],
    box: [236, 752, 474, 899],
    apart: [0, 150, 0],
    leaves: 0.32,
    waits: [0, 220, 0],
  },
  mouth: {
    name: 'Mouth',
    parts: ['mouth'],
    box: [300, 868, 410, 932],
    apart: [0, 240, 0],
    leaves: 0.4,
    waits: [0, 295, 0],
  },
};
export const EVERY_PIECE = Object.keys(PIECES) as Piece[];

const INK = '#20282D';
const RED = '#F0665A';
const GOLD = '#E9AF48';
const WHITE = '#FFFFFF';
const CREAM = '#FFF4EA';

const coat = (
  label: string,
  fur: string,
  trim: string,
  blaze: string,
  muzzle: string,
  mouth: string,
  eye: string,
  smile: string,
): Coat => ({ label, fur, trim, blaze, muzzle, mouth, eye, smile });

export const COATS = [
  coat('Black and red', INK, RED, RED, WHITE, RED, WHITE, INK),
  coat('White and pink', CREAM, '#F59A92', GOLD, '#F59A92', INK, INK, INK),
  coat('Red and white', RED, WHITE, WHITE, INK, WHITE, INK, WHITE),
  coat('Teal and yellow', '#1F7A6B', '#FFD66B', '#FFD66B', CREAM, '#FFD66B', CREAM, '#1F7A6B'),
  coat('Navy and pink', '#2A2A72', '#FF8FB1', '#9C7BE0', CREAM, '#FF8FB1', CREAM, '#2A2A72'),
  coat('Brown and cream', '#7A4A32', '#F6D9BE', '#F6D9BE', CREAM, '#F0927A', CREAM, '#7A4A32'),
];

export const PAINTS = [
  { label: 'Black', color: INK },
  { label: 'Red', color: RED },
  { label: 'Yellow', color: GOLD },
  { label: 'White', color: WHITE },
  { label: 'Teal', color: '#1F7A6B' },
  { label: 'Navy', color: '#2A2A72' },
];

/** What sits on a repainted piece has to stay visible. */
const unlike = (color: string, under: string | undefined, first: string, second: string) =>
  color !== under ? color : color === first ? second : first;

export function dress(coat: Coat, paint: Paint = {}): Look {
  const ear = (piece: Piece) => ({
    fur: paint[piece] ?? coat.fur,
    trim: unlike(coat.trim, paint[piece], WHITE, INK),
  });
  return {
    'ear-left': ear('ear-left'),
    'ear-right': ear('ear-right'),
    head: { fur: paint.head ?? coat.fur, eye: unlike(coat.eye, paint.head, INK, WHITE) },
    blaze: { blaze: paint.blaze ?? coat.blaze },
    muzzle: {
      muzzle: paint.muzzle ?? coat.muzzle,
      smile: unlike(coat.smile, paint.muzzle, INK, WHITE),
    },
    mouth: { mouth: paint.mouth ?? coat.mouth },
  };
}

/** The color a piece is known by. */
export const mainColor = (look: Look, piece: Piece) => Object.values(look[piece])[0];

/** A piece's colors as custom properties, which is how the drawing reads them. */
export const colorsOf = (look: Look, piece: Piece) =>
  Object.entries(look[piece])
    .map(([slot, color]) => `--${slot}:${color}`)
    .join(';');

export function boxAround(pieces: Piece[]): Box {
  const boxes = pieces.map((piece) => PIECES[piece].box);
  return [
    Math.min(...boxes.map((box) => box[0])),
    Math.min(...boxes.map((box) => box[1])),
    Math.max(...boxes.map((box) => box[2])),
    Math.max(...boxes.map((box) => box[3])),
  ];
}
