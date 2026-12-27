<script module lang="ts">
  import { defineMeta } from '@storybook/addon-svelte-csf';
  import PictureChooser from '$lib/components/site/landing/PictureChooser';
  import content from '$lib/content/en.json';

  const nothing = () => {};

  const { Story } = defineMeta({
    title: 'Site/Landing/PictureChooser',
    component: PictureChooser,
    tags: ['autodocs'],
    parameters: {
      docs: { description: { component: 'The one thing the landing page asks for.' } },
    },
  });
</script>

<Story name="Default" asChild>
  <div style="max-width: 26rem">
    <PictureChooser copy={content.chooser} onchoose={nothing} onsample={nothing} />
  </div>
</Story>
