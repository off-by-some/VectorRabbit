<script lang="ts">
  import Segmented from '$lib/components/primitives/forms/Segmented';
  import PanelSection from '$lib/components/primitives/layout/PanelSection';
  import type { Workspace } from '$lib/workspace/workspace.svelte';

  type Props = { workspace: Workspace };

  let { workspace }: Props = $props();

  const KINDS = [
    { value: 'artwork', label: 'Artwork' },
    { value: 'photo', label: 'Photo' },
  ] as const;
  const NOTES = {
    artwork: 'Flat colors. Smudges from saving as a JPG are cleaned up.',
    photo: 'Keeps soft shades and texture, with many more shapes.',
  };

  const guessed = $derived(workspace.kind === workspace.picture.kind);
</script>

<PanelSection
  title="Kind of picture"
  note={`${guessed ? 'Picked for you. ' : ''}${NOTES[workspace.kind]}`}
>
  <Segmented
    label="Kind of picture"
    value={workspace.kind}
    options={KINDS}
    onchange={(kind) => workspace.setKind(kind)}
  />
</PanelSection>
