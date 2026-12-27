<script lang="ts">
  import PanelSection from '$lib/components/primitives/layout/PanelSection';
  import type { Format } from '$lib/picture/export';

  type Props = { value: Format; onchange: (format: Format) => void };

  let { value, onchange }: Props = $props();

  const FORMATS = [
    { format: 'svg', name: 'SVG', use: 'Edit, cut or print' },
    { format: 'png', name: 'PNG', use: 'Share anywhere' },
    { format: 'jpg', name: 'JPG', use: 'Photos and email' },
    { format: 'webp', name: 'WebP', use: 'For websites' },
  ] as const;
</script>

<PanelSection title="Format">
  <div class="format-picker" role="group" aria-label="Format">
    {#each FORMATS as { format, name, use } (format)}
      <button type="button" aria-pressed={format === value} onclick={() => onchange(format)}>
        <strong>{name}</strong><span>{use}</span>
      </button>
    {/each}
  </div>
</PanelSection>

<style lang="scss">
  // Cards that explain themselves where there is room, a row of names where there isn't:
  // see `component.option` in the tokens.
  .format-picker {
    display: grid;
    grid-template-columns: repeat(var(--token-component-option-columns), minmax(0, 1fr));
    gap: var(--token-reference-spacing-2);
  }

  button {
    display: flex;
    flex-direction: column;
    justify-content: space-between;
    align-items: var(--token-component-option-align);
    min-block-size: var(--token-component-option-size);
    padding: var(--token-reference-spacing-2) var(--token-reference-spacing-1);
    padding-inline: clamp(0rem, 8%, var(--token-reference-spacing-3));
    border-radius: var(--token-reference-radius-lg);
    background: var(--token-theme-color-surface-sunken);
    text-align: start;
    transition: background-color var(--token-reference-motion-duration-fast);

    &[aria-pressed='true'] {
      background: var(--token-theme-color-action-background);
      color: var(--token-theme-color-action-text);
    }
  }

  strong {
    margin-block: auto;
    font-size: var(--token-component-option-text);
    letter-spacing: var(--token-reference-typography-letter-spacing-tight);
  }

  span {
    display: var(--token-component-option-detail);
    font-size: var(--token-theme-type-caption);
    font-weight: var(--token-reference-typography-weight-medium);
  }
</style>
