<script lang="ts">
  import IconButton from '$lib/components/primitives/actions/IconButton';
  import Segmented from '$lib/components/primitives/forms/Segmented';
  import Slider from '$lib/components/primitives/forms/Slider';
  import Stepper from '$lib/components/primitives/forms/Stepper';
  import PanelSection from '$lib/components/primitives/layout/PanelSection';
  import ColorEditor from '$lib/components/site/color/ColorEditor';
  import SwatchGrid from '$lib/components/site/color/SwatchGrid';
  import { MAX_COLORS, MIN_COLORS } from '$lib/editing/palette.js';
  import type { Workspace } from '$lib/workspace/workspace.svelte';

  type Props = { workspace: Workspace; sampling: boolean; onsample: () => void };

  let { workspace, sampling, onsample }: Props = $props();

  const settings = $derived(workspace.settings);
  const limited = $derived(settings.mode === 'palette');
  const chosen = $derived(settings.palette[workspace.chosen]);
  const shades = $derived(workspace.picture.palettes.at(-1) ?? settings.palette.map((c) => c.hex));

  const MODES = [
    { value: 'every', label: 'Every shade' },
    { value: 'palette', label: 'Palette' },
  ] as const;
</script>

<PanelSection title="Colors">
  {#snippet control()}
    {#if limited}
      <Stepper
        unit="color"
        value={settings.palette.length}
        min={MIN_COLORS}
        max={MAX_COLORS}
        onstep={(by) => workspace.stepColors(by)}
      />
    {/if}
  {/snippet}

  <Segmented
    label="Color mode"
    value={settings.mode}
    options={MODES}
    onchange={(mode) => workspace.set({ mode }, { wait: 0 })}
  />

  <!-- Both modes take the same room, so switching leaves the rest of the panel alone. -->
  <div class="color-panel">
    {#if limited}
      <SwatchGrid
        colors={settings.palette}
        chosen={workspace.chosen}
        onpick={(i) => (workspace.chosen = i)}
      />
    {:else}
      <div class="shades" style:background="linear-gradient(90deg, {shades.join(', ')})"></div>
    {/if}
    <div class="well">
      {#if limited && chosen}
        <ColorEditor
          color={chosen.hex}
          {sampling}
          {onsample}
          onmix={(hex) => hex && workspace.setColor({ hex }, true)}
          onset={(hex) => workspace.setColor({ hex })}
        >
          <IconButton
            icon="bin"
            variant="raised"
            tip="end"
            label="Remove this color"
            disabled={settings.palette.length <= MIN_COLORS}
            onclick={() => workspace.removeColor(workspace.chosen)}
          />
        </ColorEditor>
        <div class="opacity">
          Opacity
          <Slider
            label="Opacity"
            value={Math.round(chosen.alpha * 100)}
            step={5}
            oninput={(value) => workspace.setColor({ alpha: value / 100 }, true)}
            onchange={(value) => workspace.setColor({ alpha: value / 100 })}
          />
          <strong>{Math.round(chosen.alpha * 100)}%</strong>
        </div>
      {:else}
        <p>Keeps every shade in the picture, with soft gradients.</p>
      {/if}
    </div>
  </div>
</PanelSection>

<style lang="scss">
  .color-panel {
    display: grid;
    gap: var(--token-reference-spacing-3);
  }

  .shades {
    block-size: calc(2 * var(--token-component-swatch-size) + var(--token-reference-spacing-2));
    border-radius: var(--token-reference-radius-md);
  }

  .well {
    display: grid;
    align-content: center;
    gap: var(--token-reference-spacing-1);
    padding: var(--token-reference-spacing-3);
    // Two rows of controls.
    min-block-size: calc(
      2 * var(--token-component-control-size) + var(--token-reference-spacing-1) + 2 *
        var(--token-reference-spacing-3)
    );
    border-radius: var(--token-reference-radius-lg);
    background: var(--token-theme-color-surface-sunken);
  }

  p {
    color: var(--token-theme-color-text-secondary);
    text-align: center;
    text-wrap: balance;
  }

  .opacity {
    display: grid;
    grid-template-columns: auto minmax(0, 1fr) 2.75rem;
    align-items: center;
    gap: var(--token-reference-spacing-3);
    font-weight: var(--token-reference-typography-weight-medium);
  }

  strong {
    text-align: end;
  }
</style>
