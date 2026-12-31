// Editing a traced SVG: select, group, recolor, remove.  Pure functions: no page, no engine.
//
// The engine writes neighbours with exactly the same curve between them, once in each
// direction.  So joining shapes needs no geometry: a curve that is passed both ways lies
// inside the union and cancels, and what is left is the outline, to the last digit.
//
// Grouping merges what is one color to the eye: shapes in the same group whose paints differ by
// less than can be seen, touching or not, become one path in the color of the largest.  Traced
// shapes tile the picture and never overlap, so drawing order is free.  Shades that do differ
// visibly merge only if they were selected as one color.  Gradients merge where they were one to
// begin with: when a single gradient shows every piece in the colors it already has.

import { alongOf, averageOf, carriedOn, colorAt, readGradient, writeGradient } from './gradient';
import { fromHex, toLab } from './palette.js';

const FINE = 100;
const full = hex => hex.length === 4 ? '#' + [...hex.slice(1)].map(c => c + c).join('') : hex;
const short = hex => hex[1] === hex[2] && hex[3] === hex[4] && hex[5] === hex[6] ? `#${hex[1]}${hex[3]}${hex[5]}` : hex;   // as the engine writes it

/* ------------------------------------------------------------------ reading */
// A doc holds what never changes: every curve once, in hundredths, and the gradients.
// A state holds the shapes and groups. States are never altered, only replaced, so undo keeps old ones.
// A paint is a hex color, url(#id) for a gradient of the doc, or the text of one made since.
//   shape {loops, d, box, area, paint, alpha, group, parts}   loops: signed curve numbers from 1; minus runs backwards
//   group {id, name, hidden, parent}         parent: the group it sits in, or null
export function readDoc(svg) {
  const [, open, line] = svg.match(/^(<svg [^>]*>)[\s\S]*?stroke-width="([\d.]+)"/);
  const doc = {open, line, byColor: svg.includes('\n<g>\n'), gradients: {}, curves: [], first: null};
  const known = new Map(), shapes = [];
  const curve = p => {                     // eight numbers -> signed number of that curve
    const [ax, ay, bx, by, cx, cy, ex, ey] = p, back = ax - ex || ay - ey || bx - cx || by - cy;
    const key = back > 0 ? `${ex},${ey},${cx},${cy},${bx},${by},${ax},${ay}` : p.join();
    let n = known.get(key);
    if (!n) { doc.curves.push(back > 0 ? [ex, ey, cx, cy, bx, by, ax, ay] : p); known.set(key, n = doc.curves.length); }
    return back > 0 ? -n : n;
  };
  for (const row of svg.split('\n')) {
    const g = row.match(/^<(?:linear|radial)Gradient id="([^"]+)"/);
    if (g) { doc.gradients[`url(#${g[1]})`] = seen(row); continue; }
    const p = row.match(/^<path fill="([^"]+)" d="([^"]*)"(?: fill-opacity="([^"]+)")?/); if (!p) continue;
    const loops = [];
    for (const part of p[2].split('M').slice(1)) {
      const loop = []; let x = 0, y = 0, x0 = 0, y0 = 0;
      for (const [, letter, text] of ('M' + part).matchAll(/([Mlc])([^Mlcz]*)/g)) {
        const n = (text.match(/-?(?:\d+\.?\d*|\.\d+)/g) || []).map(v => Math.round(v * FINE));
        if (letter === 'M') { [x, y] = [x0, y0] = n; continue; }
        const [ex, ey] = [x + n.at(-2), y + n.at(-1)];
        loop.push(curve(letter === 'l' ? [x, y, x, y, ex, ey, ex, ey] : [x, y, x + n[0], y + n[1], x + n[2], y + n[3], ex, ey])); [x, y] = [ex, ey];
      }
      if (x !== x0 || y !== y0) loop.push(curve([x, y, x, y, x0, y0, x0, y0]));
      if (loop.length) loops.push(loop);
    }
    shapes.push(measured(doc, {loops, d: p[2], paint: p[1], alpha: +(p[3] ?? 1), group: null, parts: null}));
  }
  doc.first = {shapes, groups: [], cut: false};
  return doc;
}
const read = new Map();
function seen(row) {                       // what there is to know about a gradient: its average color, its stops, and its average opacity if it is see-through
  let known = read.get(row); if (known) return known;
  const gradient = readGradient(row), {color, opacity} = averageOf(gradient);
  read.set(row, known = {row, gradient, color, labs: gradient.stops.map(s => lab(s.color)), fade: gradient.stops.some(s => s.opacity < 1) && opacity});
  return known;
}
const inkOf = (doc, {paint}) => paint[0] === '<' ? seen(paint) : doc.gradients[paint];
export const gradientOf = (doc, shape) => inkOf(doc, shape)?.gradient ?? null;
const points = (doc, n) => { const c = doc.curves[Math.abs(n) - 1]; return n > 0 ? c : [c[6], c[7], c[4], c[5], c[2], c[3], c[0], c[1]]; };
function measured(doc, shape) {            // exact area under the curves, and a box around their handles
  let area = 0, l = Infinity, t = Infinity, r = -Infinity, b = -Infinity;
  for (const loop of shape.loops) for (const n of loop) {
    const [x0, y0, x1, y1, x2, y2, x3, y3] = points(doc, n);
    area += x0 * (6 * y1 + 3 * y2 + y3) + 3 * (x1 * (y2 + y3 - 2 * y0) - x2 * (y0 + y1 - 2 * y3)) - x3 * (y0 + 3 * y1 + 6 * y2);
    l = Math.min(l, x0, x1, x2); r = Math.max(r, x0, x1, x2); t = Math.min(t, y0, y1, y2); b = Math.max(b, y0, y1, y2);
  }
  return {...shape, area: Math.abs(area) / (20 * FINE * FINE), box: [l, t, r, b].map(v => v / FINE)};
}

/* ------------------------------------------------------------------ writing */
const num = (v, first) => { const s = (Math.abs(v) / FINE).toString().replace(/^0\./, '.'); return v < 0 ? '-' + s : first ? s : ' ' + s; };
const row = (letter, values) => letter + values.map((v, i) => num(v, !i)).join('');
function step(doc, n) {                    // one curve as text, a line where it is as good as straight
  const [ax, ay, bx, by, cx, cy, ex, ey] = points(doc, n), dx = ex - ax, dy = ey - ay, long = Math.hypot(dx, dy);
  const off = long && Math.max(Math.abs(dx * (by - ay) - dy * (bx - ax)), Math.abs(dx * (cy - ay) - dy * (cx - ax))) / long;
  if (long && off < 2) return row('l', [dx, dy]);
  return long || bx !== ax || by !== ay ? row('c', [bx - ax, by - ay, cx - ax, cy - ay, dx, dy]) : '';
}
const outline = (doc, loops) => loops.map(loop => row('M', points(doc, loop[0]).slice(0, 2)) + loop.map(n => step(doc, n)).join('') + 'z').join('');

export const idFrom = text => text.trim().replace(/[^\p{L}\p{N}._-]+/gu, '-').replace(/^[^\p{L}_]+|-+$/gu, '') || 'group';
const attr = text => text.replace(/[&<>"]/g, c => `&#${c.charCodeAt(0)};`);
export function writeSvg(doc, state) {
  const {shapes, groups} = shown(state), root = {list: []}, nodes = new Map(groups.map(g => [g.id, {g, list: []}]));
  for (const node of nodes.values()) (nodes.get(node.g.parent) || root).list.push(node);
  for (const s of shapes) {
    let into = nodes.get(s.group);
    if (!into) {                           // loose shapes keep the engine's layout: with a palette, one plain <g> per color
      const key = doc.byColor ? `${s.paint} ${s.alpha}` : null; into = key ? nodes.get(key) : root;
      if (!into) { nodes.set(key, into = {list: []}); root.list.push(into); }
    }
    into.list.push(s);
  }
  const urls = new Map(Object.keys(doc.gradients).map(url => [url, url])), taken = new Set([...urls.keys()].map(url => url.slice(5, -1)));
  const paintOf = ({paint}) => {           // a gradient made since the trace gets the next free id
    if (paint[0] === '<' && !urls.has(paint)) { let i = 0; while (taken.has(`g${i}`)) i++; taken.add(`g${i}`); urls.set(paint, `url(#g${i})`); }
    return urls.get(paint) ?? paint;
  };

  const order = [];
  const weigh = node => { if (node.list) node.area = node.list.reduce((sum, n) => sum + weigh(n), 0); return node.area; };
  const sort = node => { if (!node.list) { order.push(node); return; } node.list.sort((p, q) => q.area - p.area).forEach(sort); };
  weigh(root); sort(root);

  // Under the shapes, the lower of two neighbours also draws their shared edge, so no seam shows.
  const ahead = new Int32Array(doc.curves.length + 1).fill(-1), behind = ahead.slice(), under = [];
  order.forEach((s, i) => { for (const loop of s.loops) for (const n of loop) (n > 0 ? ahead : behind)[Math.abs(n)] = i; });
  const solid = s => s.alpha === 1 && !inkOf(doc, s)?.fade;
  order.forEach((s, i) => {
    if (!solid(s)) return;
    let d = '';
    for (const loop of s.loops) { let on = false; for (const n of loop) {
      const other = n > 0 ? behind[n] : ahead[-n], want = other > i && solid(order[other]);
      if (want) d += (on ? '' : row('M', points(doc, n).slice(0, 2))) + step(doc, n);
      on = want;
    } }
    if (d) under.push(`<path stroke="${paintOf(s)}" d="${d}"${nodes.get(s.group)?.g ? ` data-seam="${attr(nodes.get(s.group).g.name)}"` : ''}/>\n`);
  });

  const name = text => {                   // layer names in other editors come from ids, which hold no spaces and never repeat
    const stem = idFrom(text); let id = stem;
    for (let i = 2; taken.has(id); i++) id = `${stem}-${i}`;
    taken.add(id); return ` id="${id}"`;
  };
  // everything directly in a group, shapes and subgroups alike, carries the group's name as data-id
  const print = (node, tag = '') => {
    if (!node.list) return `<path fill="${paintOf(node)}" d="${node.d}"${node.alpha < 1 ? ` fill-opacity="${node.alpha}"` : ''}${tag}/>\n`;
    if (!node.list.length) return '';
    return `<g${node.g ? name(node.g.name) : ''}${tag}>\n${node.list.map(n => print(n, node.g ? ` data-id="${attr(node.g.name)}"` : '')).join('')}</g>\n`;
  };
  const body = root.list.map(n => print(n));
  const used = new Set(shapes.map(s => s.paint)), defs = [...urls].filter(([paint]) => used.has(paint)).map(([paint, url]) => (doc.gradients[paint]?.row ?? paint.replace(' ', ` id="${url.slice(5, -1)}" `)) + '\n');
  return `${doc.open}\n<defs>\n${defs.join('')}</defs>\n<g fill="none" stroke-width="${doc.line}">\n${under.join('')}</g>\n${body.join('')}</svg>\n`;
}

/* ---------------------------------------------------------------- selecting */
const trees = new WeakMap(), views = new WeakMap();
function treeOf({groups}) {                // group id -> the ids from the outermost group down to it
  let tree = trees.get(groups); if (tree) return tree;
  const by = new Map(groups.map(g => [g.id, g])); trees.set(groups, tree = {by, chain: new Map()});
  for (const g of groups) { const ids = []; for (let up = g; up; up = by.get(up.parent)) ids.unshift(up.id); tree.chain.set(g.id, ids); }
  return tree;
}
export const chainOf = (state, id) => treeOf(state).chain.get(id) || [];
export const members = (state, id) => { const {chain} = treeOf(state); return state.shapes.filter(s => s.group !== null && chain.get(s.group).includes(id)); };
export const isAway = (state, id) => { const {by} = treeOf(state); return chainOf(state, id).some(up => by.get(up).hidden); };
export function shown(state) {             // the same state without its hidden groups
  if (!state.groups.some(g => g.hidden)) return state;
  if (!views.has(state)) { const away = new Set(state.groups.filter(g => isAway(state, g.id)).map(g => g.id)); views.set(state, {...state, shapes: state.shapes.filter(s => !away.has(s.group)), groups: state.groups.filter(g => !away.has(g.id))}); }
  return views.get(state);
}
// What a click on a shape means: its outermost group, or one level further in once a group has been entered.
export function unitOf(state, shape, entered = null) { const chain = chainOf(state, shape.group); return chain[chain.indexOf(entered) + 1] ?? null; }
export const colorOf = (doc, shape) => inkOf(doc, shape)?.color ?? full(shape.paint);
const labs = new Map();
function lab(hex) { if (!labs.has(hex)) labs.set(hex, toLab(fromHex(hex))); return labs.get(hex); }
const labAt = (gradient, at) => { const [r, g, b] = colorAt(gradient, at); return toLab([Math.round(r), Math.round(g), Math.round(b)]); };
const gap = (a, b) => Math.hypot(a[0] - b[0], a[1] - b[1], a[2] - b[2]);
function alike(doc, p, q, reach) {         // reach: distance in CIELAB; 0 wants the very same paint
  if (p.alpha !== q.alpha) return false;
  if (p.paint === q.paint) return true;
  if (!reach) return false;
  const a = gradientOf(doc, p), b = gradientOf(doc, q);
  if (!a || !b) return apart(stopsOf(doc, p), stopsOf(doc, q)) <= reach;      // with a solid color, every color in the gradient counts
  return a.kind === b.kind && [...a.stops, ...b.stops].every(({at}) => gap(labAt(a, at), labAt(b, at)) <= reach);
}
export const sameColor = (doc, state, shape, reach = 0) => state.shapes.filter(s => alike(doc, shape, s, reach));
export function withGroups(state, list, entered = null) {   // shapes grow to the groups a click on them would take
  const picked = new Set(list), ids = new Set(list.map(s => unitOf(state, s, entered)).filter(id => id !== null));
  return state.shapes.filter(s => picked.has(s) || (s.group !== null && chainOf(state, s.group).some(id => ids.has(id))));
}
function wholeGroups(state, picked) {      // the outermost groups that lie entirely in the selection
  const partly = new Set(state.shapes.filter(s => !picked.has(s)).flatMap(s => chainOf(state, s.group)));
  return state.groups.filter(g => !partly.has(g.id) && (g.parent === null || partly.has(g.parent)));
}
export const inside = (state, [l, t, r, b]) => state.shapes.filter(({box}) => box[0] >= l && box[1] >= t && box[2] <= r && box[3] <= b);

/* ------------------------------------------------------------------ changing */
// Each change takes a state and a list of its shapes, and returns {state, picked}.
function join(doc, list) {                 // one shape from several, in the paint of the first
  if (list.length === 1) return list[0];
  const net = new Map(), from = new Map(), loops = [];
  for (const s of list) for (const loop of s.loops) for (const n of loop) net.set(Math.abs(n), (net.get(Math.abs(n)) || 0) + Math.sign(n));
  const spot = (x, y) => x * 2 ** 24 + y;
  for (const [n, k] of net) for (let i = Math.abs(k); i > 0; i--) {
    const m = n * Math.sign(k), [x, y] = points(doc, m), at = spot(x, y);
    from.has(at) ? from.get(at).push(m) : from.set(at, [m]);
  }
  for (const [start, waiting] of from) while (waiting.length) {
    const loop = []; let at = start;
    do { const n = from.get(at).pop(), p = points(doc, n); loop.push(n); at = spot(p[6], p[7]); } while (at !== start);
    loops.push(loop);
  }
  return measured(doc, {...list[0], loops, d: outline(doc, loops), parts: list.flatMap(s => s.parts || [s])});
}
export const SAME = 2.3;                   // CIELAB distance the eye can just notice
const stopsOf = (doc, s) => inkOf(doc, s)?.labs ?? [lab(colorOf(doc, s))];
const apart = (p, q) => Math.max(...p.flatMap(a => q.map(b => gap(a, b))));   // the widest gap between two paints
const flat = stops => apart(stops, stops) <= SAME;
const sheer = (doc, s) => inkOf(doc, s)?.fade ? s.paint : s.alpha;     // what must match before two shapes merge: a fade is only like itself
// Heaps of shapes that can merge; the first one gives the color.  seeds: [{shape, reach}], the colors that were picked as one.
function heapsOf(doc, list, seeds, limit) {
  const heaps = [], cells = new Map(), bySeed = new Map(), picks = seeds.map(({shape, reach}) => ({shape, reach, color: lab(colorOf(doc, shape))}));
  const cellOf = color => color.map(v => Math.floor(v / SAME));
  for (const s of [...list].sort((p, q) => q.area - p.area)) {
    const color = lab(colorOf(doc, s)), stops = stopsOf(doc, s), cell = cellOf(color);
    let pick = null, near = Infinity, heap = null;
    for (const p of picks) { const d = apart([p.color], stops); if (sheer(doc, p.shape) === sheer(doc, s) && d <= Math.max(p.reach, SAME) && d < near) { near = d; pick = p; } }
    if (pick) heap = bySeed.get(pick);
    if (!heap) {
      let best = limit;
      for (let i = -1; i < 2; i++) for (let j = -1; j < 2; j++) for (let k = -1; k < 2; k++)
        for (const h of cells.get(`${cell[0] + i},${cell[1] + j},${cell[2] + k}`) || []) {
          if (sheer(doc, h[0]) !== sheer(doc, s)) continue;
          const d = h[0].paint === s.paint ? -1 : apart(h.stops, stops);      // the very same paint always merges
          if (d < best || (d === -1 && best !== -1)) { best = d; heap = h; }
        }
    }
    if (heap) heap.push(s);
    else { heaps.push(heap = [s]); heap.stops = stops; const key = cell.join(); cells.has(key) ? cells.get(key).push(heap) : cells.set(key, [heap]); }
    if (pick && !bySeed.has(pick)) bySeed.set(pick, heap);
  }
  for (const h of heaps) { const i = h.findIndex(s => flat(stopsOf(doc, s))); if (i > 0) h.unshift(...h.splice(i, 1)); }      // a solid color leads if there is one
  return limit ? reunited(doc, heaps) : heaps;
}
// Pieces of one gradient, cut apart by something in front of it, are one shape again.  A gradient is
// carried on as far as the other piece reaches; they are one if no piece then looks any different.
function reunited(doc, heaps) {
  const out = [], ramps = [];
  for (const heap of heaps) {
    const [s] = heap, own = gradientOf(doc, s);
    if (!own || inkOf(doc, s).fade || flat(stopsOf(doc, s))) { out.push(heap); continue; }
    const looks = spot => labAt(own, alongOf(own, spot)), spots = heap.flatMap(p => spotsIn(doc, p, own)), labs = spots.map(looks);
    const fits = one => spots.every((spot, i) => gap(labAt(one, alongOf(one, spot)), labs[i]) <= SAME)
      && (one.kind === 'straight' || heap.every(({box: [l, t, r, b]}) => { const [x, y] = one.from; return x < l || x > r || y < t || y > b || gap(labAt(one, 0), looks(one.from)) <= SAME; }));
    const home = ramps.find(ramp => {
      if (ramp.gradient.kind !== own.kind || ramp.heap[0].alpha !== s.alpha) return false;
      const one = carriedOn(ramp.gradient, own);
      if (!fits(one) || (one !== ramp.gradient && !ramp.checks.every(check => check(one)))) return false;
      ramp.gradient = one; return true;
    });
    if (home) { home.heap.push(...heap); home.checks.push(fits); if (home.gradient !== home.own) home.heap.paint = writeGradient(home.gradient); }
    else { ramps.push({heap: [...heap], own, gradient: own, checks: [fits]}); out.push(ramps.at(-1).heap); }
  }
  return out;
}
const edges = new WeakMap();
function edgeOf(doc, shape) {              // points all along the outline.  Every color of a straight gradient that is inside a shape also shows at its edge
  let found = edges.get(shape); if (found) return found;
  const {box} = shape, step = Math.max(box[2] - box[0], box[3] - box[1]) * FINE / 32 || 1; edges.set(shape, found = []);
  for (const loop of shape.loops) for (const n of loop) {
    const [ax, ay, bx, by, cx, cy, ex, ey] = points(doc, n), count = Math.ceil(Math.hypot(ex - ax, ey - ay) / step) || 1;
    for (let i = 0; i < count; i++) {
      const t = i / count, u = 1 - t, [p, q, r, s] = [u ** 3, 3 * u * u * t, 3 * u * t * t, t ** 3], line = bx === ax && by === ay && cx === ex && cy === ey;
      found.push((line ? [ax + (ex - ax) * t, ay + (ey - ay) * t] : [p * ax + q * bx + r * cx + s * ex, p * ay + q * by + r * cy + s * ey]).map(v => v / FINE));
    }
  }
  return found;
}
function spotsIn(doc, shape, {kind, from}) {   // where to compare two gradients.  A round one can hide its middle from the edge, so those are compared all over the box
  const spots = [...edgeOf(doc, shape)], [l, t, r, b] = shape.box;
  if (kind === 'round') { if (from[0] > l && from[0] < r && from[1] > t && from[1] < b) spots.push(from); for (let i = 1; i < 16; i++) for (let j = 1; j < 16; j++) spots.push([l + (r - l) * i / 16, t + (b - t) * j / 16]); }
  const step = Math.ceil(spots.length / 5);      // far from each other first, so what doesn't match is found out soon
  return Array.from({length: step}, (_, i) => spots.filter((_, k) => k % step === i)).flat();
}
function tidy(doc, state, id, {seeds = [], limit = SAME} = {}) {   // inside a group, one color is one shape
  const heaps = heapsOf(doc, state.shapes.filter(s => s.group === id), seeds, limit);
  return {...state, shapes: [...state.shapes.filter(s => s.group !== id), ...heaps.map(h => h.paint ? {...join(doc, h), paint: h.paint} : join(doc, h))]};
}
function prune(state) {                    // groups left with nothing in them go
  const used = new Set(state.shapes.flatMap(s => chainOf(state, s.group))); return {...state, groups: state.groups.filter(g => used.has(g.id))};
}

export const canGroup = (state, list) => { const picked = new Set(list), whole = wholeGroups(state, picked); return !!list.length && (whole.length !== 1 || members(state, whole[0].id).length < picked.size); };
export function group(doc, state, list, seeds = []) {   // whole groups become subgroups; a single one takes in the loose shapes instead
  if (!canGroup(state, list)) return {state, picked: list, id: null};
  const picked = new Set(list), whole = wholeGroups(state, picked), within = new Set(whole.flatMap(g => members(state, g.id))), loose = new Set(list.filter(s => !within.has(s)));
  let id = whole[0]?.id, {groups} = state;
  if (whole.length !== 1) {
    const homes = new Set([...whole.map(g => g.parent), ...[...loose].map(s => s.group)]), parent = homes.size === 1 ? [...homes][0] : null, names = new Set(groups.map(g => g.name));
    let n = 1; while (names.has(`Group ${n}`)) n++;
    id = 1 + Math.max(0, ...groups.map(g => g.id));
    groups = [...groups.map(g => whole.includes(g) ? {...g, parent: id} : g), {id, name: `Group ${n}`, hidden: false, parent}];
  }
  const done = prune(tidy(doc, {...state, groups, shapes: state.shapes.map(s => loose.has(s) ? {...s, group: id} : s)}, id, {seeds}));
  return {state: done, picked: members(done, id), id};
}
export function ungroup(doc, state, list) {   // one level: subgroups move out, merged shapes come apart again
  const whole = wholeGroups(state, new Set(list)), {by} = treeOf(state), gone = new Map((whole.length ? whole : [...new Set(list.map(s => s.group))].filter(id => id !== null).map(id => by.get(id))).map(g => [g.id, g.parent]));
  const up = id => { while (gone.has(id)) id = gone.get(id); return id; }, out = new Set(), homes = new Set();
  const shapes = state.shapes.flatMap(s => {
    if (!gone.has(s.group)) { if (chainOf(state, s.group).some(id => gone.has(id))) out.add(s); return [s]; }
    const home = up(s.group), parts = (s.parts || [s]).map(p => ({...p, group: home}));
    if (home === null) for (const p of parts) out.add(p); else homes.add(home);
    return parts;
  });
  let next = {...state, shapes, groups: state.groups.filter(g => !gone.has(g.id)).map(g => gone.has(g.parent) ? {...g, parent: up(g.parent)} : g)};
  for (const home of homes) { next = tidy(doc, next, home); for (const s of members(next, home)) out.add(s); }
  next = prune(next); return {state: next, picked: next.shapes.filter(s => out.has(s))};
}
export function recolor(doc, state, list, ink) {   // ink: a hex color, or the text of a gradient
  const chosen = new Set(list), paint = ink[0] === '#' ? short(ink) : ink, marked = new Set();
  const inked = s => ({...s, paint, alpha: paint[0] === '#' && inkOf(doc, s)?.fade ? Math.round(s.alpha * inkOf(doc, s).fade * 100) / 100 : s.alpha});   // a fade becomes one color, as see-through as it was on average
  let next = {...state, shapes: state.shapes.map(s => {
    if (!chosen.has(s)) return s;
    const made = {...inked(s), parts: s.parts && s.parts.map(inked)}; marked.add(made); return made;
  })};
  for (const id of new Set(list.map(s => s.group))) {
    if (id === null) continue;
    next = tidy(doc, next, id, {limit: 0}); for (const s of next.shapes) if (s.group === id && s.paint === paint) marked.add(s);
  }
  return {state: next, picked: next.shapes.filter(s => marked.has(s))};
}
const outlines = shape => (shape.parts || [shape]).map(p => p.d);
export function sameShapes(state, list) {   // the shapes that are where these were, after colors changed or shapes merged or came apart
  const held = new Set([...list].flatMap(outlines)); return state.shapes.filter(s => outlines(s).some(d => held.has(d)));
}
export function remove(state, list) {
  const gone = new Set(list); return {state: prune({...state, cut: true, shapes: state.shapes.filter(s => !gone.has(s))}), picked: []};
}
export const hasGradient = (doc, list) => list.some(s => inkOf(doc, s)?.fade || !flat(stopsOf(doc, s)));
export const pieces = list => list.reduce((n, s) => n + (s.parts?.length || 1), 0);
export const setHidden = (state, id, hidden) => ({...state, groups: state.groups.map(g => g.id === id ? {...g, hidden} : g)});
export const rename = (state, id, name) => ({...state, groups: state.groups.map(g => g.id === id ? {...g, name} : g)});
