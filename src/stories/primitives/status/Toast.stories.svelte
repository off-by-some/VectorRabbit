<script module lang="ts">
  import { defineMeta } from '@storybook/addon-svelte-csf';
  import Toast from '$lib/components/primitives/status/Toast';

  const { Story } = defineMeta({
    title: 'Primitives/Status/Toast',
    component: Toast,
    tags: ['autodocs'],
    parameters: {
      docs: {
        description: { component: 'Dark, because it talks. Light surfaces are the ones to touch.' },
      },
    },
  });
</script>

<Story name="Default" asChild>
  <Toast>Grouped. 13 shapes merged into 7</Toast>
</Story>
