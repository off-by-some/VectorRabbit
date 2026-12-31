<script module lang="ts">
  import { defineMeta } from '@storybook/addon-svelte-csf';
  import BrightnessBar from '$lib/components/site/edit/BrightnessBar';
  import { readShade } from '$lib/editing/shade';

  const { Story } = defineMeta({
    title: 'Site/Edit/BrightnessBar',
    component: BrightnessBar,
    tags: ['autodocs'],
    parameters: {
      docs: {
        description: {
          component:
            'One color from black to white. Drag the mark, or press the bar, to change it.',
        },
      },
    },
  });
</script>

<script lang="ts">
  let shade = $state.raw(readShade('#8a4378'));
</script>

<Story name="Default" asChild>
  <div style="max-width: 20rem">
    <BrightnessBar
      {shade}
      ontry={(light) => (shade = { ...shade, light: Math.min(Math.max(light, 0), 1) })}
      onsettle={() => {}}
    />
  </div>
</Story>
