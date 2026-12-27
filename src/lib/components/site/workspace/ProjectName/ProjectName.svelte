<script lang="ts">
  import Icon from '$lib/components/primitives/media/Icon';
  import TextField from '$lib/components/primitives/forms/TextField';

  type Props = {
    name: string;
    saved: 'saved' | 'saving' | 'failed';
    onrename: (name: string) => void;
  };

  let { name, saved, onrename }: Props = $props();

  const SAVED = { saved: 'Saved', saving: 'Saving…', failed: 'Not saved' };
</script>

<div class="project-name">
  <div class="project-name__field" data-name={name}>
    <TextField variant="plain" label="Project name" value={name} onchange={onrename} />
  </div>
  <span role="status">
    {#if saved === 'saved'}<Icon name="check" size={16} weight={2.6} />{/if}{SAVED[saved]}
  </span>
</div>

<style lang="scss">
  .project-name {
    display: flex;
    align-items: center;
    gap: var(--token-reference-spacing-2);
    min-inline-size: 0;
  }

  // The field is as wide as its text, which the grid cell measures with a hidden copy.
  .project-name__field {
    display: grid;
    min-inline-size: 3rem;
    font-size: var(--token-theme-type-lead);
    font-weight: var(--token-reference-typography-weight-bold);
    letter-spacing: var(--token-reference-typography-letter-spacing-snug);

    &::after {
      content: attr(data-name);
      padding-inline: var(--token-reference-spacing-3);
      block-size: 0;
      overflow: hidden;
      white-space: pre;
    }

    :global(input) {
      // Take the width the hidden copy sets, not an input's own twenty letters.
      inline-size: 0;
      min-inline-size: 100%;
      font-weight: inherit;
      text-overflow: ellipsis;
    }
  }

  span {
    min-inline-size: 5rem; // The same for "Saved" and "Saving…".
    display: flex;
    flex: none;
    align-items: center;
    gap: var(--token-reference-spacing-1);
    color: var(--token-theme-color-text-secondary);
    font-size: var(--token-theme-type-detail);
  }
</style>
