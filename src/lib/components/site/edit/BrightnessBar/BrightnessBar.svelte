<script lang="ts">
  import ColorTrack from '$lib/components/site/edit/ColorTrack';
  import { writeShade, type Shade } from '$lib/editing/shade';

  /** One color from black to white, with a mark for how light it is now. */
  type Props = {
    shade: Shade;
    /** While it is moved. */
    ontry: (light: number) => void;
    /** Once it is let go. */
    onsettle: () => void;
  };

  let { shade, ontry, onsettle }: Props = $props();

  // A color is at its most vivid halfway, so the way there and back needs a few steps.
  const PLACES = [0, 0.25, 0.5, 0.75, 1];

  const colors = $derived(
    PLACES.map((light): [string, number] => [writeShade({ ...shade, light }), light]),
  );
  const mark = $derived({
    at: shade.light,
    color: writeShade(shade),
    label: 'Brightness',
    value: `${Math.round(shade.light * 100)}%`,
  });
</script>

<ColorTrack {colors} marks={[mark]} held={0} onslide={(_, light) => ontry(light)} {onsettle} />
