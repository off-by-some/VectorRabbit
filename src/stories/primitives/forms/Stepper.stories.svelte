<script module lang="ts">
  import { defineMeta } from '@storybook/addon-svelte-csf';
  import Stepper from '$lib/components/primitives/forms/Stepper';
  const nothing = () => {};

  const { Story } = defineMeta({
    title: 'Primitives/Forms/Stepper',
    component: Stepper,
    tags: ['autodocs'],
    parameters: {
      docs: { description: { component: 'For small counts, where a slider would be fiddly.' } },
    },
  });
</script>

<Story name="Default" asChild>
  <div style="max-width: 8rem">
    <Stepper unit="color" value={6} min={2} max={24} onstep={nothing} />
  </div>
</Story>

<Story name="At the lowest" asChild>
  <div style="max-width: 8rem">
    <Stepper unit="color" value={2} min={2} max={24} onstep={nothing} />
  </div>
</Story>
