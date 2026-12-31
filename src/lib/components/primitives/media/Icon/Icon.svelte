<script lang="ts">
  import { ICONS, SOLID, type IconName } from './icons';

  /** `size` is in px at the page's normal scale; like everything else, it follows the root. */
  type Props = { name: IconName; size?: number; weight?: number };

  let { name, size = 20, weight = 2 }: Props = $props();

  const solid = $derived(SOLID.has(name));
</script>

<svg
  class="icon"
  aria-hidden="true"
  style:--icon-size="{size / 16}rem"
  viewBox="0 0 24 24"
  fill={solid ? 'currentColor' : 'none'}
  stroke={solid ? 'none' : 'currentColor'}
  stroke-width={weight}
>
  <path d={ICONS[name]} />
</svg>

<style lang="scss">
  .icon {
    flex: none;
    inline-size: var(--icon-size);
    block-size: var(--icon-size);
    stroke-linecap: round;
    stroke-linejoin: round;
  }
</style>
