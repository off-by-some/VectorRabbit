<script lang="ts">
  import Header from '$lib/components/primitives/typography/Header';
  import RunningRabbit from '$lib/components/site/landing/RunningRabbit';
  import type { Stance } from '$lib/landing/burrow-run';
  import { SIZE } from '$lib/landing/gait';
  import type { Look } from '$lib/landing/look';
  import type { RoomName } from '$lib/landing/rooms';

  /** A room under the road, with a question and its answer. */
  type Props = {
    room: RoomName;
    label: string;
    question: string;
    answer: string;
    /** The rabbit, while he is in. */
    stance: Stance | null;
    look: Look;
  };

  let { room, label, question, answer, stance, look }: Props = $props();

  // How large he is in a drawing 400 wide, and where he stands.
  const SCALE = 0.178;
  const FLOOR = 224;
</script>

<div class="burrow-room">
  <svg viewBox="0 0 400 250" role="img" aria-label={label}>
    <use href="#den-{room}" />
    {#if stance}
      <g
        transform="translate({stance.x} {FLOOR}) scale({SCALE *
          stance.face} {SCALE}) translate({-SIZE.middle} {-SIZE.ground})"
      >
        <RunningRabbit {look} pose={stance.pose} />
      </g>
    {/if}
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

  p {
    max-inline-size: 23em;
    color: var(--token-theme-color-text-on-soil-soft);
    font-size: var(--token-theme-type-body);
    font-weight: var(--token-reference-typography-weight-medium);
    line-height: 1.5;
    text-wrap: pretty;
  }
</style>
