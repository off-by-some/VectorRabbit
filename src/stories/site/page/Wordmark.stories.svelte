<script module lang="ts">
  import { defineMeta } from '@storybook/addon-svelte-csf';
  import Wordmark from '$lib/components/site/page/Wordmark';

  const { Story } = defineMeta({
    title: 'Site/Page/Wordmark',
    component: Wordmark,
    tags: ['autodocs'],
    parameters: {
      docs: { description: { component: 'The rabbit and the name, always leading home.' } },
    },
  });
</script>

<Story name="Default" asChild>
  <Wordmark />
</Story>

<Story name="Small" asChild>
  <Wordmark size="sm" />
</Story>
