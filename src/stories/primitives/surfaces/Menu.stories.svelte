<script module lang="ts">
  import { defineMeta } from '@storybook/addon-svelte-csf';
  import Menu from '$lib/components/primitives/surfaces/Menu';

  const { Story } = defineMeta({
    title: 'Primitives/Surfaces/Menu',
    component: Menu,
    tags: ['autodocs'],
    parameters: {
      docs: { description: { component: 'A short list of things to do to one item.' } },
    },
  });
</script>

<Story name="Default" asChild>
  <div style="max-width: 13rem">
    <div style="padding: 8rem 0 0 10rem">
      <Menu label="Options" items={[{ label: 'Delete', icon: 'bin', run: () => {} }]} />
    </div>
  </div>
</Story>
