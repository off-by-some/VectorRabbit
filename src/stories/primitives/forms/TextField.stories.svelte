<script module lang="ts">
  import { defineMeta } from '@storybook/addon-svelte-csf';
  import TextField from '$lib/components/primitives/forms/TextField';

  const { Story } = defineMeta({
    title: 'Primitives/Forms/TextField',
    component: TextField,
    tags: ['autodocs'],
    parameters: {
      docs: {
        description: { component: 'Enter keeps a change, Escape puts back what was there.' },
      },
    },
  });
</script>

<Story name="Default" asChild>
  <div style="max-width: 12rem"><TextField label="Hex code" value="#ee5c50" /></div>
</Story>

<Story name="Invalid" asChild>
  <div style="max-width: 12rem"><TextField label="Hex code" value="nope" invalid /></div>
</Story>

<Story name="Plain" asChild>
  <div style="max-width: 12rem">
    <TextField label="Project name" value="Toucan" variant="plain" />
  </div>
</Story>
