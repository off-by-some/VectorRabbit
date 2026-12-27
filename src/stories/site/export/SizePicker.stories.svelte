<script module lang="ts">
  import { defineMeta } from '@storybook/addon-svelte-csf';
  import SizePicker from '$lib/components/site/export/SizePicker';
  const nothing = () => {};

  const { Story } = defineMeta({
    title: 'Site/Export/SizePicker',
    component: SizePicker,
    tags: ['autodocs'],
    parameters: {
      docs: {
        description: { component: 'Ready-made sizes, or a width of your own. The height follows.' },
      },
    },
  });
</script>

<Story name="Default" asChild>
  <div style="max-width: 21.75rem">
    <SizePicker
      value="custom"
      width={1200}
      height={900}
      note="This is just how big it opens."
      onchange={nothing}
      onwidth={nothing}
    />
  </div>
</Story>
