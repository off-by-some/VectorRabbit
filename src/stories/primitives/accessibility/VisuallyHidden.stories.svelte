<script module lang="ts">
  import { defineMeta } from '@storybook/addon-svelte-csf';
  import VisuallyHidden from '$lib/components/primitives/accessibility/VisuallyHidden';

  const { Story } = defineMeta({
    title: 'Primitives/Accessibility/VisuallyHidden',
    component: VisuallyHidden,
    tags: ['autodocs'],
    parameters: {
      docs: { description: { component: 'Words for screen readers only.' } },
    },
  });
</script>

<Story name="Default" asChild>
  <VisuallyHidden>Only read aloud</VisuallyHidden>
</Story>
