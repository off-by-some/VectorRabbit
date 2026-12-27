<script module lang="ts">
  import { defineMeta } from '@storybook/addon-svelte-csf';
  import FormatPicker from '$lib/components/site/export/FormatPicker';
  const nothing = () => {};

  const { Story } = defineMeta({
    title: 'Site/Export/FormatPicker',
    component: FormatPicker,
    tags: ['autodocs'],
    parameters: {
      docs: { description: { component: 'Four formats, each with what it is good for.' } },
    },
  });
</script>

<Story name="Default" asChild>
  <div style="max-width: 21.75rem"><FormatPicker value="svg" onchange={nothing} /></div>
</Story>
