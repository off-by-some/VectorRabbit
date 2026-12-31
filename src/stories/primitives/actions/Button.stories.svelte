<script module lang="ts">
  import { defineMeta } from '@storybook/addon-svelte-csf';
  import Button from '$lib/components/primitives/actions/Button';

  const { Story } = defineMeta({
    title: 'Primitives/Actions/Button',
    component: Button,
    tags: ['autodocs'],
    parameters: {
      docs: {
        description: {
          component:
            'Primary is for the one thing a screen wants done next, soft is for a button among other controls, and quiet is for everything beside them. Give it an `href` and it becomes a link.',
        },
      },
    },
  });
</script>

<Story name="Default" asChild>
  <div style="max-width: 22rem"><Button>Save SVG</Button></div>
</Story>

<Story name="Sizes" asChild>
  <div style="max-width: 22rem">
    <Button size="md">Trace</Button><Button size="lg" icon="step-edit">
      Edit the shapes
    </Button><Button size="xl" icon="picture" trailing>Choose a picture</Button>
  </div>
</Story>

<Story name="Soft" asChild>
  <div style="max-width: 22rem"><Button variant="soft">Copy the SVG code</Button></div>
</Story>

<Story name="Quiet" asChild>
  <div style="max-width: 22rem"><Button variant="quiet">New picture</Button></div>
</Story>

<Story name="Disabled" asChild>
  <div style="max-width: 22rem"><Button disabled icon="download">Save SVG</Button></div>
</Story>
