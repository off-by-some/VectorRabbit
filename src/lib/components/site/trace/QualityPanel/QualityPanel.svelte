<script lang="ts">
  import Segmented from '$lib/components/primitives/forms/Segmented';
  import PanelSection from '$lib/components/primitives/layout/PanelSection';
  import type { Workspace } from '$lib/workspace/workspace.svelte';

  type Props = { workspace: Workspace };

  let { workspace }: Props = $props();

  const QUALITIES = [
    { value: 'quick', label: 'Quick' },
    { value: 'balanced', label: 'Balanced' },
    { value: 'best', label: 'Best' },
  ] as const;
  const NOTES = {
    quick: 'A fast look, with the least memory.',
    balanced: 'Right for most pictures.',
    best: 'Finest edges. Slower, and best on a computer.',
  };
</script>

<PanelSection title="Quality" note={NOTES[workspace.settings.quality]}>
  <Segmented
    label="Quality"
    value={workspace.settings.quality}
    options={QUALITIES}
    onchange={(quality) => workspace.set({ quality }, { wait: 0 })}
  />
</PanelSection>
