<script module lang="ts">
  import { defineMeta } from '@storybook/addon-svelte-csf';
  import EditorDemo from '$lib/components/site/landing/EditorDemo';
  import { RABBITS } from '$lib/landing/pictures';

  const { Story } = defineMeta({
    title: 'Site/Landing/EditorDemo',
    component: EditorDemo,
    tags: ['autodocs'],
    parameters: {
      docs: {
        description: {
          component:
            'The editor itself, playing until someone takes over. Nothing done in it is kept.',
        },
      },
    },
  });
</script>

<Story name="Default" asChild>
  <EditorDemo rabbit={RABBITS[0]} />
</Story>
