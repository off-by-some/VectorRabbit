<script lang="ts">
  type Props = {
    label: string;
    /** 0 to 1 */
    value: number;
  };

  let { label, value }: Props = $props();
</script>

<div
  class="progress-bar"
  role="progressbar"
  aria-label={label}
  aria-valuemin="0"
  aria-valuemax="100"
  aria-valuenow={Math.round(value * 100)}
>
  <div style:transform="scaleX({value})"></div>
</div>

<style lang="scss">
  .progress-bar {
    overflow: hidden;
    block-size: 0.5rem;
    border-radius: var(--token-reference-radius-xs);
    background: var(--token-theme-color-border-default);
  }

  div > div {
    block-size: 100%;
    background: var(--token-theme-color-accent);
    transform-origin: left;
    transition: transform var(--token-reference-motion-duration-normal) linear;
  }
</style>
