import assert from 'node:assert/strict';
import test from 'node:test';
import { canGroup, chainOf, colorOf, group, inside, members, pieces, readDoc, recolor, remove, rename, sameColor, setHidden, shown, ungroup, withGroups, writeSvg } from '../src/lib/editing/edit.js';

// Four tiles written the way the engine writes them: neighbours share an edge, once each way.
//   red | blue      0-10, 10-20 across, 0-10 down; the edge between them is a curve
//   red | green     10-20 down
const svg = `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 20 20" width="20" height="20" preserveAspectRatio="none">
<defs>
</defs>
<g fill="none" stroke-width="1.5">
</g>
<path fill="#e00" d="M0 0l10 0c3 3 3 7 0 10l-10 0l0-10z"/>
<path fill="#00e" d="M10 0l10 0l0 10l-10 0c3-3 3-7 0-10z"/>
<path fill="#e00" d="M0 10l10 0l0 10l-10 0l0-10z"/>
<path fill="#0a0a0b" d="M10 10l10 0l0 10l-10 0l0-10z"/>
</svg>
`;
const paths = (text) => [...text.matchAll(/<path fill="([^"]+)" d="([^"]+)"([^>]*)\/>/g)].map(([, fill, d, rest]) => ({ fill, d, rest }));
const total = (state) => state.shapes.reduce((sum, shape) => sum + shape.area, 0);

test('nothing is lost by reading and writing', () => {
  const doc = readDoc(svg), out = writeSvg(doc, doc.first);
  assert.deepEqual(paths(out).map((p) => p.d).sort(), paths(svg).map((p) => p.d).sort());
  assert.equal(total(doc.first), 400);
  assert.deepEqual(readDoc(out).first.shapes.map((s) => s.area).sort(), doc.first.shapes.map((s) => s.area).sort());
});

test('grouping one color makes one path without the shared edge', () => {
  const doc = readDoc(svg), red = sameColor(doc, doc.first, doc.first.shapes[0]);
  assert.equal(red.length, 2);
  const { state, picked } = group(doc, doc.first, red);
  assert.equal(picked.length, 1);
  assert.equal(picked[0].loops.length, 1);
  assert.equal(picked[0].loops[0].length, 6);
  assert.equal(total(state), 400);
  const made = paths(writeSvg(doc, state)).filter((p) => p.fill === '#e00');
  assert.equal(made.length, 1);
  assert.match(made[0].rest, / data-id="Group 1"/);
  assert.match(writeSvg(doc, state), /<g id="Group-1">\n<path fill="#e00"/);
});

test('shapes that do not touch still become one path', () => {
  const doc = readDoc(svg), [red, , , black] = doc.first.shapes;
  const start = recolor(doc, doc.first, [black], '#ee0000').state;
  const { picked } = group(doc, start, [red, start.shapes[3]]);
  assert.equal(picked.length, 1);
  assert.equal(picked[0].loops.flat().length, 8);
});

test('a group of several colors keeps them until it is given one', () => {
  const doc = readDoc(svg), grouped = group(doc, doc.first, doc.first.shapes);
  assert.equal(grouped.picked.length, 3);
  assert.match(writeSvg(doc, grouped.state), /<g id="Group-1">\n(<path fill=[^\n]+\n){3}<\/g>/);
  const one = recolor(doc, grouped.state, grouped.picked, '#ffffff');
  assert.equal(one.picked.length, 1);
  assert.equal(one.picked[0].area, 400);
  assert.equal(paths(writeSvg(doc, one.state)).length, 1);
});

test('ungrouping brings the pieces back, regrouping included', () => {
  const doc = readDoc(svg), [a, b, c] = doc.first.shapes;
  const once = group(doc, doc.first, [a, c]);
  const twice = group(doc, once.state, [...once.picked, once.state.shapes.find((s) => s.paint === b.paint)]);
  assert.equal(twice.state.groups.length, 1);
  const { state, picked } = ungroup(doc, twice.state, twice.picked);
  assert.equal(picked.length, 3);
  assert.equal(state.groups.length, 0);
  assert.deepEqual(state.shapes.map((s) => s.d).sort(), doc.first.shapes.map((s) => s.d).sort());
});

test('selection follows groups, boxes and color distance', () => {
  const doc = readDoc(svg), { state, picked } = group(doc, doc.first, doc.first.shapes.slice(1, 3));
  assert.equal(withGroups(state, [picked[0]]).length, 2);
  assert.equal(inside(doc.first, [-1, -1, 21, 11]).length, 2);
  const near = recolor(doc, doc.first, [doc.first.shapes[0]], '#101012').state;
  assert.equal(sameColor(doc, near, near.shapes[0]).length, 1);
  assert.equal(sameColor(doc, near, near.shapes[0], 5).length, 2);
  assert.equal(colorOf(doc, near.shapes[1]), '#0000ee');
});

test('removing leaves a hole, and old states never change', () => {
  const doc = readDoc(svg), before = writeSvg(doc, doc.first), { state } = remove(doc.first, [doc.first.shapes[1]]);
  assert.equal(state.cut, true);
  assert.equal(paths(writeSvg(doc, state)).length, 3);
  assert.equal(writeSvg(doc, doc.first), before);
});

test('group names become safe, unique ids', () => {
  const doc = readDoc(svg); let { state } = group(doc, doc.first, [doc.first.shapes[0]]);
  ({ state } = group(doc, state, [state.shapes.find((s) => s.group === null)]));
  for (const g of state.groups) state = rename(state, g.id, ' 1 "Big" <beak> ');
  assert.deepEqual([...writeSvg(doc, state).matchAll(/ id="([^"]+)"/g)].map((m) => m[1]), ['Big-beak', 'Big-beak-2']);
});

const tint = (doc, colors) => colors.reduce((state, hex, i) => (hex ? recolor(doc, state, [state.shapes[i]], hex).state : state), doc.first);

test('shades that look the same merge, whatever else is in the group', () => {
  const doc = readDoc(svg), state = tint(doc, ['#83c4c0', null, '#83c5c1']), { picked } = group(doc, state, state.shapes);
  assert.equal(picked.length, 3);          // the two waves are one, blue and black stay
  assert.ok(picked.some((s) => s.parts?.length === 2 && s.paint === '#83c4c0'));
});

test('shades that differ stay apart, unless they were picked as one color', () => {
  const doc = readDoc(svg), state = tint(doc, ['#606060', '#d02020', '#6c6c6c', '#dc3030']), [grey, red] = state.shapes;
  assert.equal(group(doc, state, state.shapes).picked.length, 4);
  const seeds = [{ shape: grey, reach: 8 }, { shape: red, reach: 8 }], two = group(doc, state, state.shapes, seeds);
  assert.equal(two.picked.length, 2);
  assert.equal(two.picked.reduce((sum, s) => sum + s.area, 0), 400);
  assert.deepEqual(ungroup(doc, two.state, two.picked).picked.map((s) => s.paint).sort(), ['#606060', '#6c6c6c', '#d02020', '#dc3030']);
});

test('opacity and real gradients keep shapes apart', () => {
  const ramp = (id, a, b) => `<linearGradient id="${id}" gradientUnits="userSpaceOnUse" x1="0" y1="0" x2="0" y2="20"><stop offset="0" stop-color="${a}"/><stop offset="1" stop-color="${b}"/></linearGradient>\n`;
  const doc = readDoc(svg.replace('<defs>\n', '<defs>\n' + ramp('g0', '#808080', '#818181') + ramp('g1', '#404040', '#c0c0c0')).replace('#e00"', 'url(#g0)"').replace('#00e"', 'url(#g1)"').replace('#e00"', '#808080"'));
  const [, steep, solid] = doc.first.shapes, picked = group(doc, doc.first, doc.first.shapes, [{ shape: solid, reach: 20 }]).picked;
  assert.equal(picked.length, 3);          // a gradient too faint to see merges with the solid, the steep one never
  assert.ok(picked.some((s) => s.paint === steep.paint && !s.parts));
  const flat = readDoc(svg), clear = { ...flat.first, shapes: flat.first.shapes.map((s, i) => (i ? s : { ...s, alpha: 0.5 })) };
  assert.equal(group(flat, clear, [clear.shapes[0], clear.shapes[2]]).picked.length, 2);
});

test('a whole group takes in loose shapes, merges them and keeps its name', () => {
  const doc = readDoc(svg), [red, blue, red2] = doc.first.shapes;
  let { state, picked } = group(doc, doc.first, [red, blue]);
  state = rename(state, state.groups[0].id, 'Mountains');
  assert.equal(canGroup(state, picked), false);
  ({ state, picked } = group(doc, state, [...picked, state.shapes.find((s) => s.d === red2.d)]));
  assert.equal(picked.length, 2);
  assert.equal(pieces(picked), 3);
  assert.deepEqual(state.groups.map((g) => g.name), ['Mountains']);
});

test('grouping groups nests them, one level at a time', () => {
  const doc = readDoc(svg), [a, b, c] = doc.first.shapes, find = (state, shape) => state.shapes.find((s) => s.d === shape.d);
  const sail = group(doc, doc.first, [a, b]), hull = group(doc, sail.state, [find(sail.state, c)]);
  const boat = group(doc, hull.state, hull.state.shapes);
  let state = rename(rename(rename(boat.state, sail.id, 'Sail'), hull.id, 'Hull & "co"'), boat.id, 'Boat');
  assert.equal(boat.picked.length, 4);     // the two reds sit in different subgroups, so both stay
  assert.deepEqual(chainOf(state, sail.id), [boat.id, sail.id]);
  const out = writeSvg(doc, state);
  assert.match(out, /<g id="Boat">\n/);
  assert.match(out, /<g id="Sail" data-id="Boat">\n<path [^>]*data-id="Sail"\/>/);
  assert.match(out, /<g id="Hull-co" data-id="Boat">\n<path [^>]*data-id="Hull &#38; &#34;co&#34;"\/>/);
  assert.equal(out.match(/<g/g).length, out.match(/<\/g>/g).length);
  const red = find(state, a);              // each click goes one level further in
  assert.equal(withGroups(state, [red]).length, 4);
  assert.equal(withGroups(state, [red], boat.id).length, 2);
  assert.equal(withGroups(state, [red], sail.id).length, 1);
  const open = ungroup(doc, state, state.shapes);
  assert.deepEqual(open.state.groups.map((g) => [g.name, g.parent]), [['Sail', null], ['Hull & "co"', null]]);
  assert.equal(open.picked.length, 4);
  const inner = ungroup(doc, state, members(state, sail.id));
  assert.equal(inner.state.groups.length, 2);
  assert.equal(find(inner.state, a).group, boat.id);
  assert.equal(shown(setHidden(state, boat.id, true)).shapes.length, 0);
});

test('hidden groups stay out of the file and come back', () => {
  const doc = readDoc(svg), { state } = group(doc, doc.first, [doc.first.shapes[0]]), away = setHidden(state, state.groups[0].id, true);
  assert.equal(shown(away).shapes.length, 3);
  assert.equal(paths(writeSvg(doc, away)).length, 3);
  assert.doesNotMatch(writeSvg(doc, away), /Group-1/);
  assert.equal(writeSvg(doc, setHidden(away, state.groups[0].id, false)), writeSvg(doc, state));
});

test('outlines keep every hundredth of a pixel', () => {
  const fine = svg.replace('c3 3 3 7 0 10l-10 0l0-10z', 'c3.01 3.25 2.5 7.07 0 10l-10 0l0-10z').replace('c3-3 3-7 0-10z', 'c2.5-2.93 3.01-6.75 0-10z');
  const doc = readDoc(fine);
  assert.deepEqual(paths(writeSvg(doc, doc.first)).map((p) => p.d).sort(), paths(fine).map((p) => p.d).sort());
});

test('a fade only merges with itself, and stays see-through when it is recolored', () => {
  const fade = (id) => `<linearGradient id="${id}" x1="0" y1="0" x2="10" y2="0" gradientUnits="userSpaceOnUse"><stop stop-color="#e00"/><stop offset="1" stop-color="#e00" stop-opacity="0.2"/></linearGradient>\n`;
  const doc = readDoc(svg.replace('<defs>\n', `<defs>\n${fade('g0')}`).replace('<path fill="#e00"', '<path fill="url(#g0)"'));
  const faded = doc.first.shapes.find((s) => s.paint.startsWith('url')), red = doc.first.shapes.find((s) => s.paint === '#e00');
  const both = group(doc, doc.first, [faded, red]);
  assert.equal(both.picked.length, 2);
  assert.doesNotMatch(writeSvg(doc, doc.first), /<path stroke="url/);
  const [made] = recolor(doc, doc.first, [faded], '#123456').picked;
  assert.equal(made.alpha, 0.6);
});
