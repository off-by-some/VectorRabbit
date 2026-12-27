<script lang="ts">
  import PanelSection from '$lib/components/primitives/layout/PanelSection';
  import ColorEditor from '$lib/components/site/color/ColorEditor';
  import SwatchGrid from '$lib/components/site/color/SwatchGrid';
  import type { Editor } from '$lib/workspace/editor.svelte';

  /** Colors for what is selected. Always here, so the picture is never covered to use them. */
  type Props = {
    editor: Editor;
    inks: string[];
    sampling: boolean;
    onsample: () => void;
    onpick: (hex: string) => void;
  };

  let { editor, inks, sampling, onsample, onpick }: Props = $props();

  const idle = $derived(!editor.picked.size);
  const one = $derived(editor.colors.length === 1);
</script>

<PanelSection title="Colors">
  <SwatchGrid
    numbered
    disabled={idle}
    colors={inks.map((hex) => ({ hex }))}
    chosen={one ? inks.indexOf(editor.colors[0]) : -1}
    onhover={(i) => (editor.tint = i === null || idle ? null : inks[i])}
    onpick={(i) => onpick(inks[i])}
  />
  <ColorEditor
    color={editor.tint ?? editor.colors[0] ?? inks[0]}
    mixed={!one && !editor.tint}
    disabled={idle}
    {sampling}
    {onsample}
    onmix={(hex) => (editor.tint = hex)}
    onset={(hex) => {
      editor.keepColor(hex);
      onpick(hex);
    }}
  />
</PanelSection>
