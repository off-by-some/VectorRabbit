<script lang="ts">
  import Button from '$lib/components/primitives/actions/Button';
  import Icon from '$lib/components/primitives/media/Icon';
  import Card from '$lib/components/primitives/surfaces/Card';
  import RabbitFace from '$lib/components/site/landing/RabbitFace';
  import { countShapes, inside, isFolder, merged, type Folder } from '$lib/landing/folders';
  import { boxAround, EVERY_PIECE, type Piece } from '$lib/landing/rabbit';
  import type { StoryRabbit } from '$lib/landing/story.svelte';
  import { plural } from '$lib/utils/format';

  /** The editor's Group and Ungroup, and its list of groups, with what merged spelled out. */
  type Props = { rabbit: StoryRabbit };

  let { rabbit }: Props = $props();

  const folders = $derived(rabbit.units.filter(isFolder).reverse());
  const loose = $derived(rabbit.units.filter((unit) => !isFolder(unit)));

  const holds = (folder: Folder, name?: string): boolean =>
    folder.name === name || folder.kids.some((kid) => isFolder(kid) && holds(kid, name));
  const inOrder = (pieces: Piece[]) => EVERY_PIECE.filter((piece) => pieces.includes(piece));

  /** A square around them, with a little air. */
  function framing(pieces: Piece[]) {
    const [left, top, right, bottom] = boxAround(pieces);
    const side = Math.max(right - left, bottom - top) + 60;
    return `${(left + right - side) / 2} ${(top + bottom - side) / 2} ${side} ${side}`;
  }
</script>

{#snippet line(name: string, pieces: Piece[], count: number)}
  <RabbitFace look={rabbit.look} pieces={inOrder(pieces)} edge={0} viewBox={framing(pieces)} />
  <b>{name}</b>
  <span>{count}</span>
{/snippet}

{#snippet group(folder: Folder)}
  <li>
    <button
      type="button"
      class="row"
      aria-expanded={holds(folder, rabbit.open)}
      onclick={() => (rabbit.open = rabbit.open === folder.name ? undefined : folder.name)}
    >
      <i class="fold"><Icon name="caret" size={16} weight={2.6} /></i>
      {@render line(folder.name, inside(folder), countShapes(folder, rabbit.look))}
    </button>
    {#if holds(folder, rabbit.open)}
      <ul>
        {#each merged(folder, rabbit.look) as { color, count } (color)}
          <li class="merge">
            {#if count > 1}
              <!-- eslint-disable-next-line svelte/require-each-key -->
              {#each { length: count }}<i class="chip" style:background={color}></i>{/each}
              <Icon name="into" size={18} weight={2.4} />
            {/if}
            <i class="chip" style:background={color}></i>
            {count > 1 ? `${count} became 1` : '1 shape'}
          </li>
        {/each}
        {#each folder.kids.filter(isFolder) as kid (kid.name)}{@render group(kid)}{/each}
      </ul>
    {/if}
  </li>
{/snippet}

<Card padding="md">
  <div class="tools" role="toolbar" aria-label="Selected shapes">
    <strong aria-live="polite">
      {rabbit.count ? plural(rabbit.count, 'shape') : 'Tap a piece'}
    </strong>
    <Button icon="group" aria-disabled={!rabbit.canJoin} onclick={rabbit.join}>Group</Button>
    <Button
      variant="soft"
      icon="ungroup"
      aria-label="Ungroup"
      aria-disabled={!rabbit.canPart}
      onclick={rabbit.part}
    >
      <span class="ungroup">Ungroup</span>
    </Button>
  </div>
  <ul class="list">
    {#each folders as folder (folder.name)}{@render group(folder)}{/each}
    {#if loose.length}
      <li class="row row--loose">
        {@render line(
          'Not grouped yet',
          loose.flatMap(inside),
          loose.reduce((sum, unit) => sum + countShapes(unit, rabbit.look), 0),
        )}
      </li>
    {/if}
  </ul>
</Card>

<style lang="scss">
  @use 'lib/components/primitives/root' as root;

  .tools {
    container-type: inline-size;
    display: flex;
    align-items: center;
    gap: var(--token-reference-spacing-2);
    padding: 0 0 var(--token-reference-spacing-3) var(--token-reference-spacing-2);
    border-block-end: 1px solid var(--token-theme-color-border-default);
    color: var(--token-theme-color-text-primary);
  }

  strong {
    flex: 1;
    font-size: var(--token-theme-type-emphasis);
    text-align: start;
    white-space: nowrap;
  }

  // The icon says it on the smallest phones.
  @container (max-width: 17rem) {
    .ungroup {
      display: none;
    }
  }

  // Tall enough for the usual steps, so the page holds still.
  .list {
    min-block-size: 12.5rem;
    padding-block-start: var(--token-reference-spacing-2);
    color: var(--token-theme-color-text-secondary);
    text-align: start;

    ul {
      padding-inline-start: var(--token-reference-spacing-5);
    }
  }

  .row {
    @include root.control(3rem);

    --row-thumb: 2.25rem;

    display: grid;
    grid-template-columns: auto var(--row-thumb) minmax(0, 1fr) auto;
    align-items: center;
    gap: var(--token-reference-spacing-3);
    inline-size: 100%;
    padding-inline: var(--token-reference-spacing-2);
    font-size: var(--token-theme-type-body);
    font-weight: inherit;
    text-align: start;

    :global(svg:not(.icon)) {
      block-size: var(--row-thumb);
      border-radius: var(--token-reference-radius-sm);
      background: var(--token-theme-color-transparency-thumb);
    }
  }

  button.row {
    @include root.hover {
      background: var(--token-theme-color-surface-sunken);
    }
  }

  .row--loose {
    grid-template-columns: var(--row-thumb) minmax(0, 1fr) auto;
    padding-inline-start: 2.25rem;
    opacity: 0.75;
  }

  b {
    color: var(--token-theme-color-text-primary);
  }

  .fold {
    transition: transform var(--token-reference-motion-duration-fast);

    [aria-expanded='true'] & {
      transform: rotate(90deg);
    }
  }

  .merge {
    display: flex;
    align-items: center;
    gap: var(--token-reference-spacing-2);
    min-block-size: 2rem;
    padding-inline-start: var(--token-reference-spacing-4);
  }

  .chip {
    @include root.chip(1.25rem);
  }
</style>
