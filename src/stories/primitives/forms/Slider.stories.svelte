<script module lang="ts">
  import { defineMeta } from '@storybook/addon-svelte-csf';
  import Slider from '$lib/components/primitives/forms/Slider';

  const { Story } = defineMeta({
    title: 'Primitives/Forms/Slider',
    component: Slider,
    tags: ['autodocs'],
    parameters: {
      docs: {
        description: {
          component: '`oninput` follows the drag; `onchange` fires once, when it is let go.',
        },
      },
    },
  });
</script>

<Story name="Default" asChild>
  <div style="max-width: 20rem"><Slider label="Detail" value={40} /></div>
</Story>
