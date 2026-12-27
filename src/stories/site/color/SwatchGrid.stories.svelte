<script module lang="ts">
  import { defineMeta } from '@storybook/addon-svelte-csf';
  import SwatchGrid from '$lib/components/site/color/SwatchGrid';

  const nothing = () => {};
  const colors = ['#2f2442', '#8b5b3e', '#21796b', '#e63946', '#f3901d', '#4cc9f0', '#fff8ec'].map(
    (hex) => ({ hex }),
  );

  const { Story } = defineMeta({
    title: 'Site/Color/SwatchGrid',
    component: SwatchGrid,
    tags: ['autodocs'],
    parameters: {
      docs: {
        description: {
          component:
            'The colors of a picture. Trace and Edit share it, so a color sits in the same place in both.',
        },
      },
    },
  });
</script>

<Story name="Default" asChild>
  <div style="max-width: 20rem"><SwatchGrid {colors} chosen={1} onpick={nothing} /></div>
</Story>

<Story name="Numbered" asChild>
  <div style="max-width: 20rem"><SwatchGrid {colors} numbered onpick={nothing} /></div>
</Story>

<Story name="Nothing selected" asChild>
  <div style="max-width: 20rem"><SwatchGrid {colors} numbered disabled onpick={nothing} /></div>
</Story>
