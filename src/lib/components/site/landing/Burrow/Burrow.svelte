<script lang="ts">
  import { onMount } from 'svelte';
  import Band from '$lib/components/primitives/layout/Band';
  import BurrowRoom from '$lib/components/site/landing/BurrowRoom';
  import ChapterWords from '$lib/components/site/landing/ChapterWords';
  import { burrowRun, type Stance } from '$lib/landing/burrow-run';
  import type { Look } from '$lib/landing/look';
  import { ROOMS, type RoomName } from '$lib/landing/rooms';

  /** Under the van's road: where the rabbit lives, and the questions people ask. */
  type Props = {
    /** Of the rabbit who lives here. */
    look: Look;
    title: string;
    text: string;
    rooms: Record<RoomName, { label: string; question: string; answer: string }>;
  };

  let { look, title, text, rooms }: Props = $props();

  // How tall they are, and where they grow.
  const CARROTS = [
    { at: '5%', height: 5.75, color: 'var(--token-theme-color-art-accent-soft)' },
    { at: '12%', height: 3.625, color: 'var(--token-theme-color-art-gold)' },
    { at: '24%', height: 4.625, color: 'var(--token-theme-color-art-accent-soft)' },
  ];

  /** How he is in each room. He is in two of them while he goes from one to the other. */
  let stances = $state.raw<(Stance | null)[]>(ROOMS.map(() => null));

  let list: HTMLElement;
  onMount(() =>
    burrowRun(
      [...list.querySelectorAll<HTMLElement>('.room')],
      ROOMS.map(({ spot }) => spot),
      (room, stance) => {
        stances = stances.map((old, i) => (i === room ? stance : old));
      },
    ),
  );
</script>

<Band tone="soil">
  <ul bind:this={list}>
    <li class="words"><ChapterWords {title} {text} /></li>
    {#each ROOMS as { name }, i (name)}
      <li class="room room--{name}">
        <BurrowRoom room={name} {...rooms[name]} {look} stance={stances[i]} />
      </li>
    {/each}
  </ul>
  {#snippet bleed()}
    <div class="shaft"></div>
    {#each CARROTS as { at, height, color } (at)}
      <svg
        class="carrot"
        viewBox="0 0 60 150"
        aria-hidden="true"
        style:--at={at}
        style:--long="{height}rem"
        style:--carrot={color}
      >
        <use href="#carrot" />
      </svg>
    {/each}
  {/snippet}
</Band>

<style lang="scss">
  @use 'environments';

  // Measured on the drawings, 400 wide and 250 tall: a door's top and the floor.
  $door: 31%;
  $floor: 51.5%;

  ul {
    --gap: var(--token-feature-burrow-gap);
    --gutter: var(--token-feature-burrow-gutter);

    display: grid;
    grid-template-columns: var(--token-feature-burrow-columns);
    justify-content: center;
    gap: var(--gap) var(--gutter);
    // Down past the roots.
    margin-block-start: calc(var(--token-feature-landing-space) * 0.3);
    text-align: var(--token-feature-landing-align);
  }

  .words {
    align-self: center;
  }

  .room {
    position: relative;
    cursor: pointer;

    // A way in from above.
    &::before {
      content: '';
      position: absolute;
      inset-block-start: calc(var(--gap) * -1);
      inset-inline-start: 50%;
      inline-size: 3.75rem;
      block-size: calc(var(--gap) + 0.5rem);
      margin-inline-start: -1.875rem;
      background: linear-gradient(to top, var(--token-theme-color-surface-tunnel), transparent);
    }
  }

  .shaft {
    display: none;
  }

  .carrot {
    position: absolute;
    inset-block-start: 0;
    inset-inline-start: var(--at);
    block-size: calc(var(--long) * var(--token-feature-burrow-carrots));
    aspect-ratio: 60 / 150;
  }

  .carrot:nth-of-type(3) {
    inset-inline: auto 9%;
  }

  @include environments.when(paired) {
    .words {
      grid-column: 1 / -1;
    }

    .room--bedroom {
      grid-column: 1 / -1;
      justify-self: center;
      inline-size: calc(50% - var(--gutter) / 2);
    }
  }

  // Three to a row, there is space to dig between them.
  @include environments.when(burrowed) {
    .room::before {
      display: none;
    }

    .room--gallery,
    .room--pantry,
    .room--bedroom {
      &::before {
        display: block;
        inset-block-start: 0;
        inset-inline-start: calc(var(--gutter) * -1 - 0.25rem);
        inline-size: calc(var(--gutter) + 0.5rem);
        block-size: 0;
        margin: $door 0 0;
        padding-block-start: $floor - $door;
        background: var(--token-theme-color-surface-tunnel);
      }
    }

    // Round the right-hand side, to the row below.
    .room--gallery::after {
      content: '';
      position: absolute;
      inset-block: 0;
      inset-inline-start: calc(100% - 0.2rem);
      inline-size: clamp(1.125rem, calc(var(--token-theme-layout-gutter) - 0.5rem), 3.5rem);
      margin-block: $door calc(var(--gap) * -1 - #{$floor});
      border-radius: 0 2.5rem 2.5rem 0;
      background: var(--token-theme-color-surface-tunnel);
    }

    .shaft {
      display: block;
      position: absolute;
      inset-block-start: 0;
      inset-inline-start: 50%;
      inline-size: 4.75rem;
      block-size: calc(var(--token-feature-landing-space) * 1.3 + 2.5rem);
      margin-inline-start: -2.375rem;
      background: var(--token-theme-color-surface-tunnel);
    }

    .carrot:nth-of-type(3) {
      inset-inline: var(--at) auto;
    }
  }
</style>
