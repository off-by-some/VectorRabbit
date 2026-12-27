<script module lang="ts">
  import { defineMeta } from '@storybook/addon-svelte-csf';
  import Section from '$lib/components/primitives/layout/Section';

  const { Story } = defineMeta({
    title: 'Primitives/Layout/Section',
    component: Section,
    tags: ['autodocs'],
    parameters: {
      docs: {
        description: { component: 'A band of an ordinary page, with something beside its title.' },
      },
    },
  });
</script>

<Story name="Default" asChild>
  <Section title="Recent projects">Content</Section>
</Story>
