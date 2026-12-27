<script module lang="ts">
  import { defineMeta } from '@storybook/addon-svelte-csf';
  import Segmented from '$lib/components/primitives/forms/Segmented';
  const nothing = () => {};
  const options = [
    { value: 'quick', label: 'Quick' },
    { value: 'balanced', label: 'Balanced' },
    { value: 'best', label: 'Best' },
  ];

  const { Story } = defineMeta({
    title: 'Primitives/Forms/Segmented',
    component: Segmented,
    tags: ['autodocs'],
    parameters: {
      docs: {
        description: {
          component: 'One choice from a few. Real radio buttons underneath, so arrow keys work.',
        },
      },
    },
  });
</script>

<Story name="Default" asChild>
  <div style="max-width: 20rem">
    <Segmented label="Quality" value="balanced" {options} onchange={nothing} />
  </div>
</Story>
