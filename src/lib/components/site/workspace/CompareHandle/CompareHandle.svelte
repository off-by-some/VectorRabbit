<script lang="ts">
  import Icon from '$lib/components/primitives/media/Icon';
</script>

<!--
  What there is to take hold of between before and after: a line as tall as its box, and a grip.
  Whoever draws it says where it goes and what moving it does.
-->
<span class="line"></span>
<span class="grip"><Icon name="compare" size={22} weight={2.4} /></span>

<style lang="scss">
  .line {
    position: absolute;
    inset-block: 0;
    inset-inline-start: calc(50% - 0.125rem);
    inline-size: 0.25rem;
    background: var(--token-theme-color-marks-halo);
    box-shadow: 0 0 0 1px var(--token-theme-color-marks-handle);
  }

  .grip {
    position: relative;
    display: grid;
    place-items: center;
    inline-size: 3rem;
    block-size: 3rem;
    border: 0.25rem solid var(--token-theme-color-marks-halo);
    border-radius: var(--token-reference-radius-full);
    background: var(--token-theme-color-marks-handle);
    color: var(--token-theme-color-marks-halo);

    :global(:focus-visible) > & {
      outline: var(--token-theme-focus-outline);
    }
  }
</style>
