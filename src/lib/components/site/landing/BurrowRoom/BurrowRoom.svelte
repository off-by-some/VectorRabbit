<script lang="ts">
  import Header from '$lib/components/primitives/typography/Header';
  import type { RoomName } from '$lib/landing/rooms';

  /**
   * A room under the road, with a question and its answer. `burrowRun` moves the rabbit that is
   * drawn in it, who wears --fur and --trim.
   */
  type Props = { room: RoomName; label: string; question: string; answer: string };

  let { room, label, question, answer }: Props = $props();
</script>

<div class="burrow-room">
  <svg viewBox="0 0 400 250" role="img" aria-label={label}>
    <use href="#den-{room}" />
    <g data-bunny visibility="hidden">
      <path class="halo" />
      <path class="fur" />
      <path class="trim" />
    </g>
  </svg>
  <Header level={3} role="name">{question}</Header>
  <p>{answer}</p>
</div>

<style lang="scss">
  .burrow-room {
    position: relative;
    display: grid;
    justify-items: var(--token-feature-landing-align);
    gap: var(--token-reference-spacing-2);
  }

  svg {
    inline-size: 100%;
    aspect-ratio: 400 / 250;
    margin-block-end: var(--token-reference-spacing-3);
    overflow: hidden;
    border-radius: 27% 27% 7% 7% / 43% 43% 11% 11%;
  }

  .halo {
    fill: var(--token-theme-color-art-paper);
    stroke: var(--token-theme-color-art-paper);
    stroke-width: 44;
    stroke-linejoin: round;
  }

  .fur {
    fill: var(--fur);
  }

  .trim {
    fill: var(--trim);
  }

  p {
    max-inline-size: 23em;
    color: var(--token-theme-color-text-on-soil-soft);
    font-size: var(--token-theme-type-body);
    font-weight: var(--token-reference-typography-weight-medium);
    line-height: 1.5;
    text-wrap: pretty;
  }
</style>
