import { describe, expect, test } from 'vitest';
import { colorOf, gradientOf, setHidden, type Shape } from '$lib/editing/edit.js';
import { PALETTES, PICKED, RABBITS, readRabbit } from './pictures';
import { StoryRabbit } from './story.svelte';

const outlines = (shapes: Iterable<Shape>) =>
  [...shapes].flatMap((shape) => (shape.parts ?? [shape]).map(({ d }) => d)).sort();

describe.each(RABBITS)('$label', (rabbit) => {
  const { names, groups } = readRabbit(rabbit);
  const open = () => {
    const story = new StoryRabbit();
    story.start(rabbit);
    return story;
  };

  test('has a name for every shape, and something for each part of the page', () => {
    const known = [...names.values()];
    expect(known).not.toContain('Shape');
    expect(new Set(known).size).toBe(known.length);
    for (const wanted of Object.values<readonly string[]>(PICKED))
      expect(wanted.some((name) => known.includes(name))).toBe(true);
    expect(groups.map(({ name }) => name)).toContain('Background');
  });

  test('is one drawing with three selections', () => {
    const story = open();
    const { group, color, depth } = story.editors;
    const all = [group, color, depth];
    const picked = all.map((editor) => outlines(editor.picked));

    color.useColor('#1f7a6b');
    story.join();
    expect(story.tag).toBe('Face');
    color.useColor('#e9af48');
    group.ungroup();

    expect(new Set(all.map((editor) => editor.state)).size).toBe(1);
    expect(outlines(depth.picked)).toEqual(picked[2]);
    expect(outlines(color.picked)).toEqual(expect.arrayContaining(picked[1]));
    for (const editor of all)
      for (const shape of editor.picked) expect(editor.state.shapes).toContain(shape);
  });

  test('is known by the one under the page, down to what it wears', () => {
    const story = open();
    const { color, group } = story.editors;
    expect(rabbit.worn.length).toBeGreaterThan(0);
    for (const { of } of rabbit.worn) expect([...names.values()]).toContain(of);

    const [{ of }] = rabbit.worn;
    color.select(color.state.shapes.filter(({ d }) => names.get(d) === of));
    color.useColor('#1f7a6b');
    expect(story.look.paints.get(of)?.paint).toBe('#1f7a6b');
    expect(typeof story.look.paints.get('Inner left ear')?.paint).toBe('object');

    // Hidden there, it is gone from here.
    const { shapes } = group.state;
    group.select(shapes.filter(({ d }) => names.get(d) === 'Mouth' || names.get(d) === 'Smile'));
    group.group();
    const made = group.state.groups.at(-1)!;
    group.adopt(setHidden(group.state, made.id, true));
    color.adopt(group.state);
    expect(story.look.paints.has('Mouth')).toBe(false);
  });

  test('selects a group as one, and goes into it on the second click', () => {
    const { editors, titleOf, join } = open();
    join();
    const { color } = editors;
    // Shapes of one color are one shape in there.
    const cheeks = color.state.shapes.find((shape) =>
      (shape.parts ?? [shape]).some(({ d }) => names.get(d) === 'Cheeks'),
    );
    color.selectNone();
    color.pickShape(cheeks, 'replace', false);
    expect(titleOf(color)).toBe('Face');
    color.pickShape(cheeks, 'replace', true);
    expect(color.list).toEqual([cheeks]);
  });

  test('takes back each change, wherever it was made', () => {
    const story = open();
    const { color, group } = story.editors;
    const steps = [color.state];
    const did = () => steps.push(color.state);
    expect(story.canUndo).toBe(false);
    color.useColor('#1f7a6b');
    did();
    story.join();
    did();
    story.wear(PALETTES[2]);

    for (const { shapes } of steps.reverse()) {
      story.undo();
      expect(color.state.shapes).toBe(shapes);
      expect(group.state).toBe(color.state);
    }
    expect(story.palette).toBe(PALETTES[0]);
    expect(story.canUndo).toBe(false);
  });

  test('has a copy with the same colors, and all its shapes apart', () => {
    const story = open();
    story.wear(PALETTES[4]);
    story.join();
    const { doc, names: kept } = readRabbit(story.copy);

    expect([...kept.values()].sort()).toEqual([...names.values()].sort());
    for (const shape of doc.first.shapes) {
      const { paint } = story.look.paints.get(kept.get(shape.d)!)!;
      expect(gradientOf(doc, shape) ?? colorOf(doc, shape)).toEqual(paint);
    }
  });

  test('wears any palette, and takes it off again', () => {
    const story = open();
    const before = story.editors.color.state.shapes.map(({ paint }) => paint);
    for (const palette of PALETTES.slice(1)) {
      story.wear(palette);
      expect(story.look.paints.get('Fur')?.paint).toBe(palette.paints.Fur);
    }
    story.wear(PALETTES[0]);
    expect(story.editors.color.state.shapes.map(({ paint }) => paint)).toEqual(before);
  });
});
