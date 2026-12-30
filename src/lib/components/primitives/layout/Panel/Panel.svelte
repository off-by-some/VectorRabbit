<script lang="ts">
  import type { Snippet } from 'svelte';

  /**
   * The workspace's controls: beside the picture, or under it in one centered column.
   * Sections scroll. The footer stays put and is always the same height, so the main
   * button is in the same place in every step.
   */
  type Props = {
    label: string;
    children?: Snippet;
    /** One quiet line above the main button. */
    facts?: Snippet;
    action?: Snippet;
    /** On a stacked screen the step tabs lead on, so a footer that only does that can go. */
    onlyWide?: boolean;
    /** On a stacked screen: one line in place of the sections, which leaves the room to the picture. */
    line?: Snippet | null;
  };

  let { label, children, facts, action, onlyWide = false, line }: Props = $props();
</script>

<aside class={['panel', line && 'panel--line']} aria-label={label}>
  {#if line}
    <div class="panel__line"><div class="panel__column">{@render line()}</div></div>
  {/if}
  <div class="panel__body">
    <div class="panel__column">{@render children?.()}</div>
  </div>
  {#if action}
    <div class={['panel__footer', onlyWide && 'panel__footer--only-wide']}>
      <div class="panel__column">
        <div class="panel__facts">{@render facts?.()}</div>
        {@render action()}
      </div>
    </div>
  {/if}
</aside>

<style lang="scss">
  @use 'styles/environments' as environments;

  .panel {
    grid-area: panel;
    display: flex;
    flex-direction: column;
    min-block-size: 0;
    background: var(--token-theme-color-surface-raised);
    box-shadow: 0 0 0 1px var(--token-theme-color-border-default);
  }

  .panel__column {
    inline-size: min(100%, var(--token-feature-workspace-column));
    margin-inline: auto;
  }

  // The sections stay as they were left, out of sight.
  .panel--line .panel__body {
    display: none;
  }

  .panel__line {
    padding: var(--token-reference-spacing-2) var(--token-reference-spacing-4);
  }

  // Shadows at the top and bottom edge that show only while there is more to scroll to:
  // two covers travel with the content, over two shadows that don't.
  .panel__body {
    --cover: var(--token-theme-color-surface-raised);
    --shade: var(--token-theme-color-border-swatch);

    flex: 1;
    min-block-size: 0;
    overflow-y: auto;
    overscroll-behavior: contain;
    scrollbar-width: thin;
    background:
      linear-gradient(var(--cover) 40%, transparent) top / 100% 2rem no-repeat local,
      linear-gradient(transparent, var(--cover) 60%) bottom / 100% 2rem no-repeat local,
      linear-gradient(var(--shade), transparent) top / 100% 0.625rem no-repeat scroll,
      linear-gradient(transparent, var(--shade)) bottom / 100% 0.625rem no-repeat scroll;
  }

  .panel__footer {
    padding-block: var(--token-reference-spacing-3) var(--token-reference-spacing-5);
    border-block-start: 1px solid var(--token-theme-color-border-default);

    .panel__column {
      display: grid;
      gap: var(--token-reference-spacing-2);
      padding-inline: var(--token-reference-spacing-6);
    }
  }

  .panel__facts {
    display: var(--token-feature-workspace-facts);
    align-items: center;
    justify-content: space-between;
    min-block-size: 1.5rem;
    color: var(--token-theme-color-text-secondary);
    font-size: var(--token-theme-type-detail);
  }

  @include environments.when(short) {
    .panel__footer {
      padding-block: var(--token-reference-spacing-2);
    }
  }

  .panel__footer--only-wide {
    display: none;

    @include environments.when(wide) {
      display: block;
    }
  }
</style>
