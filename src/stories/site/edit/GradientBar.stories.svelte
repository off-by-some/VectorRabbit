<script module lang="ts">
  import { defineMeta } from '@storybook/addon-svelte-csf';
  import GradientBar from '$lib/components/site/edit/GradientBar';
  import type { Gradient } from '$lib/editing/gradient';

  const { Story } = defineMeta({
    title: 'Site/Edit/GradientBar',
    component: GradientBar,
    tags: ['autodocs'],
    parameters: {
      docs: {
        description: {
          component:
            'The colors of a gradient from start to end. Drag one to slide it, or click between them to add one.',
        },
      },
    },
  });
</script>

<script lang="ts">
  let stop = $state(1);
  let gradient = $state.raw<Gradient>({
    kind: 'straight',
    from: [0, 0],
    to: [1, 0],
    width: 0,
    stops: [
      { at: 0, color: '#2f3077', opacity: 1 },
      { at: 0.45, color: '#b0518f', opacity: 1 },
      { at: 1, color: '#fecf79', opacity: 1 },
    ],
  });
</script>

<Story name="Default" asChild>
  <div style="max-width: 20rem">
    <GradientBar
      {gradient}
      {stop}
      onpick={(index) => (stop = index)}
      ontry={(next) => (gradient = next)}
      onset={(next) => (gradient = next)}
      onsettle={() => {}}
    />
  </div>
</Story>
