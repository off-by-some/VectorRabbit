<script lang="ts">
  import type { Snippet } from 'svelte';
  import type { Attachment } from 'svelte/attachments';
  import PanelSection from '$lib/components/primitives/layout/PanelSection';
  import ColorEditor, {
    type Sampler,
  } from '$lib/components/site/color/ColorEditor/ColorEditor.svelte';
  import InkSwatches from '$lib/components/site/edit/InkSwatches';
  import type { Editor } from '$lib/workspace/editor.svelte';

  /**
   * The picture's colors and gradients. They go to what is selected; with nothing selected,
   * they select what has them. Always here, so the picture is never covered to use them.
   */
  type Props = {
    editor: Editor;
    sampler: Sampler;
    /** Beside the title. */
    control?: Snippet;
    grip?: Attachment<HTMLElement>;
  };

  let { editor, sampler, control, grip }: Props = $props();
</script>

<PanelSection title="Colors" {control} {grip}>
  <InkSwatches {editor} />
  <ColorEditor
    color={editor.color}
    mixed={editor.mixed}
    disabled={!editor.picked.size}
    {sampler}
    onmix={(hex) => editor.tryColor(hex)}
    onset={(hex) => editor.useColor(hex)}
  />
</PanelSection>
