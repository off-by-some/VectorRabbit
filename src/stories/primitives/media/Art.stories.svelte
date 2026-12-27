<script module lang="ts">
  import { defineMeta } from '@storybook/addon-svelte-csf';
  import Art from '$lib/components/primitives/media/Art';

  const { Story } = defineMeta({
    title: 'Primitives/Media/Art',
    component: Art,
    tags: ['autodocs'],
    parameters: {
      docs: {
        description: {
          component:
            'Drawings from `assets/art`, written into the page once. They wear the theme’s colors, and a coat changes them.',
        },
      },
    },
  });
</script>

<Story name="Rabbit" asChild>
  <Art name="rabbit" height="16rem" />
</Story>

<Story name="Another coat" asChild>
  <Art name="face" coat="accent" height="10rem" />
</Story>
