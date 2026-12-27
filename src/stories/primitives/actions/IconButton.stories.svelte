<script module lang="ts">
  import { defineMeta } from '@storybook/addon-svelte-csf';
  import IconButton from '$lib/components/primitives/actions/IconButton';

  const { Story } = defineMeta({
    title: 'Primitives/Actions/IconButton',
    component: IconButton,
    tags: ['autodocs'],
    parameters: {
      docs: {
        description: {
          component:
            'Its label is read aloud and shown as a tip, with the keys spelled for the visitor’s keyboard. A disabled one can still be pointed at, so its tip can be read.',
        },
      },
    },
  });
</script>

<Story name="Default" asChild>
  <IconButton icon="group" label="Group" keys="Mod G" tip="start" />
</Story>

<Story name="Pressed" asChild>
  <IconButton icon="hand" label="Move the picture" pressed tip="start" />
</Story>

<Story name="Disabled" asChild>
  <IconButton icon="undo" label="Undo" disabled tip="start" />
</Story>
