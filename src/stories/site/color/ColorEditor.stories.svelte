<script module lang="ts">
  import { defineMeta } from '@storybook/addon-svelte-csf';
  import ColorEditor from '$lib/components/site/color/ColorEditor';
  const nothing = () => {};

  const { Story } = defineMeta({
    title: 'Site/Color/ColorEditor',
    component: ColorEditor,
    tags: ['autodocs'],
    parameters: {
      docs: {
        description: {
          component:
            'One color, three ways in: the system picker, a hex code, or the picture. Trace and Edit share it.',
        },
      },
    },
  });
</script>

<Story name="Default" asChild>
  <div style="max-width: 20rem">
    <ColorEditor
      color="#55afa0"
      sampling={false}
      onmix={nothing}
      onset={nothing}
      onsample={nothing}
    />
  </div>
</Story>
