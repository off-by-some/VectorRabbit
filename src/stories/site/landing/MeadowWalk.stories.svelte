<script module lang="ts">
  import { defineMeta } from '@storybook/addon-svelte-csf';
  import MeadowWalk from '$lib/components/site/landing/MeadowWalk';

  const { Story } = defineMeta({
    title: 'Site/Landing/MeadowWalk',
    component: MeadowWalk,
    tags: ['autodocs'],
    parameters: {
      docs: { description: { component: 'Drag the rabbit. Pixels ahead of it, shapes behind.' } },
    },
  });
</script>

<Story name="Default" asChild>
  <MeadowWalk />
</Story>
