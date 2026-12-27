<script lang="ts">
  import Slider from '$lib/components/primitives/forms/Slider';
  import PanelSection from '$lib/components/primitives/layout/PanelSection';
  import type { Workspace } from '$lib/workspace/workspace.svelte';

  type Props = { workspace: Workspace };

  let { workspace }: Props = $props();

  const nameOf = (detail: number) =>
    detail < -5
      ? 'Much simpler'
      : detail < 0
        ? 'Simpler'
        : detail === 0
          ? 'Standard'
          : detail <= 5
            ? 'Finer'
            : 'Finest';
</script>

<PanelSection title="Detail">
  <Slider
    label="Detail"
    min={-10}
    max={10}
    value={workspace.settings.detail}
    valueText={nameOf(workspace.settings.detail)}
    oninput={(detail) => workspace.set({ detail }, { mixing: true })}
    onchange={(detail) => workspace.set({ detail })}
  />
  <div><span>Simple shapes</span><span>Fine detail</span></div>
</PanelSection>

<style lang="scss">
  div {
    display: flex;
    justify-content: space-between;
    margin-block-start: calc(-1 * var(--token-reference-spacing-4));
    color: var(--token-theme-color-text-secondary);
  }
</style>
