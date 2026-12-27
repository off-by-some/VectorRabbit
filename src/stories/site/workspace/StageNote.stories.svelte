<script module lang="ts">
  import { defineMeta } from '@storybook/addon-svelte-csf';
  import StageNote from '$lib/components/site/workspace/StageNote';

  const { Story } = defineMeta({
    title: 'Site/Workspace/StageNote',
    component: StageNote,
    tags: ['autodocs'],
    parameters: {
      docs: { description: { component: 'What to do here, in the band under the picture.' } },
    },
  });
</script>

<Story name="Default" asChild><StageNote>Drag the bar to compare</StageNote></Story>
