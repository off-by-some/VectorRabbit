<script lang="ts">
  import ColorTrack from '$lib/components/site/edit/ColorTrack';
  import {
    inCss,
    withoutStop,
    withStopAdded,
    withStopAt,
    type Gradient,
  } from '$lib/editing/gradient';

  /** A gradient laid out from start to end. Its colors slide, and a click adds one. */
  type Props = {
    gradient: Gradient;
    /** Which color is in hand. */
    stop: number;
    onpick: (index: number) => void;
    /** While one is dragged. */
    ontry: (gradient: Gradient) => void;
    /** Once it is let go. */
    onsettle: () => void;
    onset: (gradient: Gradient) => void;
  };

  let { gradient, stop, onpick, ontry, onsettle, onset }: Props = $props();

  const marks = $derived(
    gradient.stops.map(({ at, color }, i) => ({
      at,
      color,
      label: `Color ${i + 1}`,
      value: `${color}, at ${Math.round(at * 100)}%`,
    })),
  );
</script>

<ColorTrack
  colors={gradient.stops.map((s) => [inCss(s), s.at])}
  {marks}
  held={stop}
  {onpick}
  onslide={(index, at) => ontry(withStopAt(gradient, index, at))}
  {onsettle}
  onadd={(at) => {
    const made = withStopAdded(gradient, at);
    onset(made.gradient);
    onpick(made.index);
  }}
  onremove={(index) => {
    onset(withoutStop(gradient, index));
    onpick(Math.max(0, index - 1));
  }}
/>
