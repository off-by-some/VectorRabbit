<script lang="ts">
  import Art from '$lib/components/primitives/media/Art';
</script>

<!-- Looks over the top of the finished picture. -->
<div class="peeking-rabbit" aria-hidden="true">
  <div><Art name="face" height="100%" /></div>
</div>

<style lang="scss">
  .peeking-rabbit {
    // Down to just under the eyes.
    block-size: calc(var(--token-feature-stage-band) * 0.78);
    margin-inline-end: var(--token-reference-spacing-6);
    overflow: hidden;
  }

  div > div {
    block-size: 134%;
    animation: peek var(--token-reference-motion-duration-slow)
      var(--token-reference-motion-easing-spring) backwards;
  }

  @keyframes peek {
    from {
      transform: translateY(80%);
    }
  }
</style>
