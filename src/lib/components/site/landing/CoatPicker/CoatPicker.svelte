<script lang="ts">
  import RabbitFace from '$lib/components/site/landing/RabbitFace';
  import { COATS, dress, EVERY_PIECE } from '$lib/landing/rabbit';
  import type { StoryRabbit } from '$lib/landing/story.svelte';

  type Props = { rabbit: StoryRabbit };

  let { rabbit }: Props = $props();
</script>

<div class="coat-picker" role="group" aria-label="Coats">
  {#each COATS as coat, i (coat.label)}
    <button
      type="button"
      aria-label={coat.label}
      aria-pressed={rabbit.coat === i}
      onclick={() => rabbit.wear(i)}
    >
      <RabbitFace look={dress(coat)} pieces={EVERY_PIECE} edge={52} />
    </button>
  {/each}
</div>

<style lang="scss">
  .coat-picker {
    display: grid;
    grid-template-columns: repeat(6, minmax(0, 1fr));
    gap: var(--token-reference-spacing-2);
  }

  button {
    aspect-ratio: 5 / 6;
    padding: 12% 10%;
    border-radius: var(--token-reference-radius-xl);
    background: color-mix(in srgb, var(--token-theme-color-art-paper) 28%, transparent);
    transition: transform var(--token-reference-motion-duration-normal)
      var(--token-reference-motion-easing-spring);

    @media (hover: hover) {
      &:hover {
        transform: translateY(-0.375rem) rotate(-1.5deg);
      }
    }

    &[aria-pressed='true'] {
      background: var(--token-theme-color-art-paper);
      box-shadow: 0 0 0 0.1875rem currentcolor;
    }
  }
</style>
