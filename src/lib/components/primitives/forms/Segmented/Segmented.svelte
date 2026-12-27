<script lang="ts" generics="Value extends string">
  /** One choice from a few. Real radio buttons underneath, so arrow keys work. */
  type Props = {
    label: string;
    value: Value;
    options: readonly { value: Value; label: string }[];
    onchange: (value: Value) => void;
  };

  let { label, value, options, onchange }: Props = $props();

  const name = $props.id();
</script>

<div class="segmented" role="radiogroup" aria-label={label}>
  {#each options as option (option.value)}
    <label class="segmented__option">
      <input
        type="radio"
        {name}
        value={option.value}
        checked={option.value === value}
        onchange={() => onchange(option.value)}
      />
      {option.label}
    </label>
  {/each}
</div>

<style lang="scss">
  .segmented {
    display: flex;
    gap: var(--token-reference-spacing-1);
    padding: var(--token-reference-spacing-1);
    border-radius: var(--token-reference-radius-lg);
    background: var(--token-theme-color-surface-sunken);
  }

  .segmented__option {
    position: relative;
    flex: 1;
    display: grid;
    place-items: center;
    min-block-size: calc(var(--token-component-control-size) - var(--token-reference-spacing-1));
    border-radius: var(--token-reference-radius-sm);
    font-size: var(--token-theme-type-detail);
    font-weight: var(--token-reference-typography-weight-bold);
    white-space: nowrap;
    cursor: pointer;
    transition: background-color var(--token-reference-motion-duration-fast);

    &:has(:checked) {
      background: var(--token-theme-color-surface-raised);
    }

    &:has(:focus-visible) {
      outline: var(--token-theme-focus-outline);
    }
  }

  input {
    position: absolute;
    inset: 0;
    opacity: 0;
    cursor: pointer;
  }
</style>
