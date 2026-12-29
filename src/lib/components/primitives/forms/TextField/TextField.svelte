<script lang="ts">
  import { onMount } from 'svelte';

  type Props = {
    label: string;
    value: string;
    variant?: 'outlined' | 'plain';
    placeholder?: string;
    invalid?: boolean;
    /** Start typing at once: for a field that appears when asked for. */
    focused?: boolean;
    /** Every keystroke. */
    oninput?: (value: string) => void;
    /** Enter, or leaving the field. */
    onchange?: (value: string) => void;
    [key: string]: unknown;
  };

  let {
    label,
    value,
    variant = 'outlined',
    placeholder,
    invalid = false,
    focused = false,
    oninput,
    onchange,
    ...rest
  }: Props = $props();

  let before = '';
  /** What is being typed. It stays as typed, even when `value` follows along with every key. */
  let draft = $state<string | null>(null);
  let input: HTMLInputElement | undefined;

  // A new value from elsewhere replaces text that was left behind.
  $effect.pre(() => {
    void value;
    if (input !== document.activeElement) draft = null;
  });

  onMount(() => {
    if (focused) input?.focus();
  });

  function onkeydown(event: KeyboardEvent & { currentTarget: HTMLInputElement }) {
    if (event.key === 'Enter') event.currentTarget.blur();
    if (event.key === 'Escape') {
      draft = before;
      event.currentTarget.value = before;
      oninput?.(before);
      event.currentTarget.blur();
    }
    event.stopPropagation();
  }
</script>

<input
  bind:this={input}
  class="text-field text-field--{variant}"
  type="text"
  autocomplete="off"
  spellcheck="false"
  aria-label={label}
  aria-invalid={invalid || undefined}
  {placeholder}
  value={draft ?? value}
  {onkeydown}
  onfocus={(event) => {
    before = event.currentTarget.value;
    event.currentTarget.select();
  }}
  oninput={(event) => {
    draft = event.currentTarget.value;
    oninput?.(draft);
  }}
  onchange={(event) => onchange?.(event.currentTarget.value)}
  onfocusout={() => {
    // Text that was turned down stays, to be corrected.
    if (!invalid) draft = null;
  }}
  {...rest}
/>

<style lang="scss">
  .text-field {
    min-inline-size: 0;
    inline-size: 100%;
    block-size: var(--token-component-control-size);
    padding-inline: var(--token-reference-spacing-3);
    border-radius: var(--token-reference-radius-md);
    // Safari zooms the page into any field smaller than this.
    font-size: max(16px, 1em);
    font-weight: var(--token-reference-typography-weight-medium);

    &:disabled {
      opacity: 0.5;
    }

    &[aria-invalid] {
      outline: 2px solid var(--token-theme-color-accent);
    }
  }

  .text-field--outlined {
    border: 1px solid var(--token-theme-color-border-field);
    background: var(--token-theme-color-surface-raised);
  }
</style>
