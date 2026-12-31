<script lang="ts">
  import SwatchGrid from '$lib/components/site/color/SwatchGrid';
  import { cssOf } from '$lib/editing/gradient';
  import type { Editor } from '$lib/workspace/editor.svelte';

  type Props = {
    editor: Editor;
    /** A single line that scrolls, for the smallest room. */
    line?: boolean;
  };

  let { editor, line = false }: Props = $props();
</script>

<SwatchGrid
  layout={line ? 'line' : 'grid'}
  numbered={!line}
  colors={editor.inks.map(({ paint, gradient }) =>
    gradient ? { hex: gradient.stops[0].color, gradient: cssOf(gradient) } : { hex: paint },
  )}
  chosen={editor.ink}
  onhover={(i) => editor.try(i === null ? null : editor.inks[i])}
  onpick={(i) => editor.use(editor.inks[i])}
/>
