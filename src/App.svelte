<script lang="ts">
  import { onMount, untrack } from 'svelte';
  import Landing from '$lib/Landing.svelte';
  import ProjectsPage from '$lib/ProjectsPage.svelte';
  import WorkspacePage from '$lib/WorkspacePage.svelte';
  import Toast from '$lib/components/primitives/status/Toast';
  import DropCover from '$lib/components/site/page/DropCover';
  import NavLink from '$lib/components/site/page/NavLink';
  import { notices } from '$lib/notices.svelte';
  import { library } from '$lib/projects/library.svelte';
  import { router } from '$lib/router.svelte';
  import { session } from '$lib/workspace/session.svelte';

  const route = $derived(router.route);

  onMount(() => router.start());
  $effect(() => {
    const id = route.page === 'work' ? route.id : null;
    // Only the address decides which project is open, not whatever following it looks at.
    untrack(() => {
      void session.follow(id).then(() => {
        // Coming back to a shelf shows what was just saved.
        if (!id) void library.refresh();
      });
    });
  });

  // Until a project has been read, stay on the page it was opened from.
  let shelf = $state<'home' | 'projects' | null>(null);
  $effect.pre(() => {
    if (route.page !== 'work') shelf = route.page;
  });
  const page = $derived(route.page === 'work' && !session.workspace ? shelf : route.page);
</script>

{#if page === 'home'}
  <Landing />
{:else if page === 'projects'}
  <ProjectsPage />
{:else if session.workspace && route.page === 'work'}
  {#key session.workspace}
    <WorkspacePage workspace={session.workspace} step={route.step} />
  {/key}
{/if}

<DropCover onfile={session.start} />
{#if notices.current}
  <div class="notice">
    <Toast>
      {notices.current.text}
      {#if notices.current.action}
        <NavLink onclick={notices.current.action.run}>{notices.current.action.label}</NavLink>
      {/if}
    </Toast>
  </div>
{/if}

<style lang="scss">
  .notice {
    position: fixed;
    z-index: var(--token-reference-layer-popover);
    // Clear of the top bar, and of the tools along the bottom.
    inset: calc(var(--token-feature-header) + var(--token-reference-spacing-2))
      var(--token-reference-spacing-4) auto;
    display: grid;
    justify-items: center;
    pointer-events: none;

    > :global(*) {
      pointer-events: auto;
    }
  }
</style>
