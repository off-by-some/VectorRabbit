<script lang="ts">
  import { dropFiles } from '$lib/components/primitives/behavior/drop-files';
  import Header from '$lib/components/primitives/typography/Header';

  /** Takes a picture dropped or pasted anywhere, and says so while one is held over the page. */
  type Props = { onfile: (file: File) => void };

  let { onfile }: Props = $props();

  let over = $state(false);

  $effect(() => dropFiles({ onfile, onhover: (now) => (over = now) }));
</script>

{#if over}
  <div class="drop-cover"><Header role="title">Drop it right here</Header></div>
{/if}

<style lang="scss">
  .drop-cover {
    position: fixed;
    inset: 0;
    z-index: var(--token-reference-layer-popover);
    display: grid;
    place-items: center;
    background: var(--token-theme-color-surface-brand);
    color: var(--token-theme-color-text-on-brand);
    pointer-events: none;
  }
</style>
