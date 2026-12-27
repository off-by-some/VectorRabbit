<script lang="ts">
  import Button from '$lib/components/primitives/actions/Button';
  import PanelSection from '$lib/components/primitives/layout/PanelSection';

  /** Tracing again would replace the shapes someone has been working on. */
  type Props = { ondiscard: () => void };

  let { ondiscard }: Props = $props();
</script>

<PanelSection title="Your edits are safe">
  <p>These settings redraw every shape, so they’re off while you have edits.</p>
  <Button variant="soft" onclick={ondiscard}>Undo my edits and trace again</Button>
</PanelSection>
