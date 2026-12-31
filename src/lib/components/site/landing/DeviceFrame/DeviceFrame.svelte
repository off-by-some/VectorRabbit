<script module lang="ts">
  export type Device = 'laptop' | 'phone';
</script>

<script lang="ts">
  import type { Snippet } from 'svelte';

  /** A computer or a phone with something real on its screen, laid out full size and shown small. */
  type Props = { device: Device; children: Snippet };

  let { device, children }: Props = $props();

  let shown = $state(0);
  let full = $state(0);
</script>

<div class="device device--{device}">
  <div class="device__case">
    <div class="device__glass" bind:clientWidth={shown}>
      <div
        class="device__screen"
        bind:clientWidth={full}
        style:transform="scale({full ? shown / full : 0})"
      >
        {@render children()}
      </div>
    </div>
  </div>
  {#if device === 'laptop'}<div class="device__base"></div>{/if}
</div>

<style lang="scss">
  .device {
    max-inline-size: 100%;
  }

  // How large the screen is before it is shown small: room for a whole editor.
  .device--laptop {
    --width: 66;
    --height: 41;

    inline-size: 41rem;
  }

  .device--phone {
    --width: 24.375;
    --height: 47.5;

    inline-size: 19rem;
  }

  .device__case {
    background: var(--token-theme-color-art-ink);

    .device--laptop & {
      margin-inline: 6%;
      padding: 1.6% 1.6% 0;
      border-radius: 1.125rem 1.125rem 0 0;
    }

    .device--phone & {
      padding: 0.625rem;
      border-radius: 2.25rem;
    }
  }

  .device__glass {
    position: relative;
    aspect-ratio: var(--width) / var(--height);
    overflow: hidden;
    background: var(--token-theme-color-surface-stage);

    .device--laptop & {
      border-radius: 0.375rem 0.375rem 0 0;
    }

    .device--phone & {
      border-radius: 1.6875rem;
    }
  }

  .device__screen {
    position: absolute;
    inline-size: calc(var(--width) * 1rem);
    block-size: calc(var(--height) * 1rem);
    transform-origin: 0 0;
  }

  .device__base {
    display: grid;
    justify-items: center;
    block-size: 1.5rem;
    background: var(--token-theme-color-art-ink);
    clip-path: polygon(0 0, 100% 0, 95.5% 100%, 4.5% 100%);

    // A notch to open it by.
    &::before {
      content: '';
      inline-size: 14%;
      block-size: 0.4375rem;
      border-radius: 0 0 0.375rem 0.375rem;
      background: var(--token-theme-color-art-stone);
    }
  }
</style>
