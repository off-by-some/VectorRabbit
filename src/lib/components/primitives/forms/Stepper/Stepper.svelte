<script lang="ts">
  import IconButton from '$lib/components/primitives/actions/IconButton';

  type Props = {
    /** "color" reads as "One color fewer" and "One color more". */
    unit: string;
    value: number;
    min: number;
    max: number;
    onstep: (by: -1 | 1) => void;
  };

  let { unit, value, min, max, onstep }: Props = $props();
</script>

<div class="stepper" role="group" aria-label="Number of {unit}s">
  <IconButton
    icon="minus"
    variant="soft"
    tip="none"
    label="One {unit} fewer"
    disabled={value <= min}
    onclick={() => onstep(-1)}
  />
  <span aria-live="polite">{value}</span>
  <IconButton
    icon="plus"
    variant="soft"
    tip="none"
    label="One {unit} more"
    disabled={value >= max}
    onclick={() => onstep(1)}
  />
</div>

<style lang="scss">
  .stepper {
    display: flex;
    align-items: center;
    border-radius: var(--token-reference-radius-md);
    background: var(--token-theme-color-surface-sunken);
  }

  span {
    inline-size: 1.75rem; // Two digits, so nothing shifts from 9 to 10.
    text-align: center;
    font-size: var(--token-theme-type-emphasis);
    font-weight: var(--token-reference-typography-weight-bold);
  }
</style>
