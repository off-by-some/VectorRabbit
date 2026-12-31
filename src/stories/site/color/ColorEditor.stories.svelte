<script module lang="ts">
  import { defineMeta } from '@storybook/addon-svelte-csf';
  import ColorEditor from '$lib/components/site/color/ColorEditor';

  const { Story } = defineMeta({
    title: 'Site/Color/ColorEditor',
    component: ColorEditor,
    tags: ['autodocs'],
    parameters: {
      docs: {
        description: {
          component:
            'One color, three ways in: the system picker, a hex code, or the picture. Trace, Edit and the landing page share it.',
        },
      },
    },
  });

  const nothing = () => {};
</script>

<Story name="Default" asChild>
  <div style="max-width: 20rem">
    <ColorEditor
      color="#55afa0"
      sampler={{ active: false, toggle: nothing }}
      onmix={nothing}
      onset={nothing}
    />
  </div>
</Story>

<Story name="No picture" asChild>
  <div style="max-width: 20rem">
    <ColorEditor color="#55afa0" onmix={nothing} onset={nothing} />
  </div>
</Story>

<Story name="Mixed" asChild>
  <div style="max-width: 20rem">
    <ColorEditor color="#55afa0" mixed onmix={nothing} onset={nothing} />
  </div>
</Story>
