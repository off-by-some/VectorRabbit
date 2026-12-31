<script lang="ts">
  import type { Snippet } from 'svelte';
  import Art from '$lib/components/primitives/media/Art';

  /**
   * The frame every step shares: top bar, step tabs, and a grid with two places in it,
   * `stage` for the picture and `panel` for its controls.
   */
  type Props = {
    /** Where the logo leads. Left out, this is part of another page. */
    home?: string;
    name: Snippet;
    steps: Snippet;
    actions?: Snippet;
    children?: Snippet;
  };

  let { home, name, steps, actions, children }: Props = $props();
</script>

<div class="workspace-shell">
  <div class="workspace-shell__name">
    {#if home}
      <a class="workspace-shell__logo" href={home} aria-label="Back to your projects">
        <Art name="face" height="2.5rem" />
      </a>
    {:else}
      <span class="workspace-shell__logo"><Art name="face" height="2.5rem" /></span>
    {/if}
    {@render name()}
  </div>
  <div class="workspace-shell__steps">{@render steps()}</div>
  <div class="workspace-shell__actions">{@render actions?.()}</div>
  <svelte:element this={home ? 'main' : 'div'} class="workspace-shell__main">
    {@render children?.()}
  </svelte:element>
</div>

<style lang="scss">
  @use 'styles/environments' as environments;

  .workspace-shell {
    position: fixed;
    inset: 0;
    display: grid;
    grid-template:
      'name actions' var(--token-feature-workspace-header)
      'main main' minmax(0, 1fr)
      'steps steps' auto
      / minmax(0, 1fr) auto;
    align-items: center;
    padding-block-end: env(safe-area-inset-bottom);
    background: var(--token-theme-color-surface-raised);

    @include environments.when(wide) {
      // The tabs sit in the middle until the name needs the room.
      grid-template:
        'name steps actions' var(--token-feature-workspace-header)
        'main main main' minmax(0, 1fr)
        / minmax(min(17rem, 100% - 25rem), 1fr) auto minmax(auto, 1fr);
    }
  }

  .workspace-shell__name {
    grid-area: name;
    display: flex;
    align-items: center;
    padding-inline: var(--token-reference-spacing-4);
    min-inline-size: 0;
  }

  .workspace-shell__logo {
    flex: none;
    display: grid;
    place-items: center;
    inline-size: var(--token-component-control-size);
    block-size: 3rem;
  }

  // Under the picture, the tabs keep to the same column as the controls above them.
  .workspace-shell__steps {
    grid-area: steps;
    box-shadow: 0 -1px var(--token-theme-color-border-default);

    > :global(*) {
      inline-size: min(100%, var(--token-feature-workspace-column));
      margin-inline: auto;
    }

    @include environments.when(wide) {
      box-shadow: none;
      inline-size: 21rem;
    }
  }

  .workspace-shell__actions {
    grid-area: actions;
    display: flex;
    justify-content: flex-end;
    padding-inline-end: var(--token-reference-spacing-3);
  }

  .workspace-shell__main {
    grid-area: main;
    align-self: stretch;
    position: relative;
    display: grid;
    grid-template:
      'stage' minmax(0, 52fr)
      'panel' minmax(0, 48fr)
      / minmax(0, 1fr);
    min-block-size: 0;
    box-shadow: 0 0 0 1px var(--token-theme-color-border-default);

    &:has(> :global(.panel--line)) {
      grid-template-rows: minmax(0, 1fr) auto;
    }

    @include environments.when(wide) {
      grid-template:
        'stage panel' minmax(0, 1fr)
        / minmax(0, 1fr) var(--token-feature-workspace-panel);
    }
  }
</style>
