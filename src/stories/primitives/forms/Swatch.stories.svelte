<script module lang="ts">
  import { defineMeta } from '@storybook/addon-svelte-csf';
  import Swatch from '$lib/components/primitives/forms/Swatch';

  const { Story } = defineMeta({
    title: 'Primitives/Forms/Swatch',
    component: Swatch,
    tags: ['autodocs'],
    parameters: {
      docs: {
        description: {
          component:
            'A pan of color. `onpick` makes it a button; `onmix` opens the system color picker.',
        },
      },
    },
  });
</script>

<Story name="Default" asChild>
  <div style="max-width: 4rem"><Swatch color="#ee5c50" label="Poppy" /></div>
</Story>

<Story name="Pressed" asChild>
  <div style="max-width: 4rem"><Swatch color="#e9af48" label="Marigold" pressed /></div>
</Story>

<Story name="See-through" asChild>
  <div style="max-width: 4rem"><Swatch color="#ee5c50" label="Poppy, half gone" alpha={0.5} /></div>
</Story>
