<script module lang="ts">
  import { defineMeta } from '@storybook/addon-svelte-csf';
  import Dialog from '$lib/components/primitives/surfaces/Dialog';
  const nothing = () => {};

  const { Story } = defineMeta({
    title: 'Primitives/Surfaces/Dialog',
    component: Dialog,
    tags: ['autodocs'],
    parameters: {
      docs: {
        description: {
          component: 'One question, two answers. Escape and the backdrop both mean no.',
        },
      },
    },
  });
</script>

<Story name="Open" asChild>
  <Dialog
    open
    title="Undo all your edits?"
    message="The picture goes back to how it was first traced."
    yes="Undo my edits"
    no="Keep them"
    onanswer={nothing}
  />
</Story>
