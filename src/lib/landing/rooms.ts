// The rooms under the road, in the order they are visited on the way down. Each has a drawing
// in assets/art called den-<name>, and its question in content/en.json.
export const ROOMS = [
  { name: 'studio', spot: 112 },
  { name: 'gallery', spot: 122 },
  { name: 'workshop', spot: 112 },
  { name: 'pantry', spot: 118 },
  { name: 'bedroom', spot: 156 },
] as const;

export type RoomName = (typeof ROOMS)[number]['name'];
