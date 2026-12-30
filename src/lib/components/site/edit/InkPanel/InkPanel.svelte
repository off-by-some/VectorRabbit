<script lang="ts">
  import type { Snippet } from 'svelte';
  import type { Attachment } from 'svelte/attachments';
  import PanelSection from '$lib/components/primitives/layout/PanelSection';
  import ColorEditor from '$lib/components/site/color/ColorEditor';
  import InkSwatches from '$lib/components/site/edit/InkSwatches';
  import type { Editor } from '$lib/workspace/editor.svelte';

  /**
   * The picture's colors and gradients. They go to what is selected; with nothing selected,
   * they select what has them. Always here, so the picture is never covered to use them.
   */
  type Props = {
    editor: Editor;
    sampling: boolean;
    onsample: () => void;
    /** Beside the title. */
    control?: Snippet;
    grip?: Attachment<HTMLElement>;
  };

  let { editor, sampling, onsample, control, grip }: Props = $props();
</script>

<PanelSection title="Colors" {control} {grip}>
  <InkSwatches {editor} />
  <ColorEditor
    color={editor.color}
    mixed={editor.mixed}
    disabled={!editor.picked.size}
    {sampling}
    {onsample}
    onmix={(hex) => editor.tryColor(hex)}
    onset={(hex) => editor.useColor(hex)}
  />
</PanelSection>
