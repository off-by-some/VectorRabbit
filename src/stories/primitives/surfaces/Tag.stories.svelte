<script module lang="ts">
  import { defineMeta } from '@storybook/addon-svelte-csf';
  import Tag from '$lib/components/primitives/surfaces/Tag';

  const { Story } = defineMeta({
    title: 'Primitives/Surfaces/Tag',
    component: Tag,
    tags: ['autodocs'],
    parameters: {
      docs: { description: { component: 'A label over a picture.' } },
    },
  });
</script>

<Story name="Light" asChild>
  <div style="max-width: 6rem"><Tag>Original</Tag></div>
</Story>

<Story name="Dark" asChild>
  <div style="max-width: 6rem"><Tag tone="dark">Traced</Tag></div>
</Story>
