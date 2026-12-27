<script module lang="ts">
  import { defineMeta } from '@storybook/addon-svelte-csf';
  import PanelSection from '$lib/components/primitives/layout/PanelSection';

  const { Story } = defineMeta({
    title: 'Primitives/Layout/PanelSection',
    component: PanelSection,
    tags: ['autodocs'],
    parameters: {
      docs: {
        description: { component: 'A titled group of controls, ruled off from the one above.' },
      },
    },
  });
</script>

<Story name="Default" asChild>
  <div style="max-width: 21.75rem">
    <PanelSection title="Quality" note="Right for most pictures.">Controls</PanelSection>
  </div>
</Story>
