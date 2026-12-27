<script lang="ts">
  import Button from '$lib/components/primitives/actions/Button';
  import SiteHeader from '$lib/components/site/page/SiteHeader';
  import ProjectShelf from '$lib/components/site/projects/ProjectShelf';
  import { library } from '$lib/projects/library.svelte';
  import { session } from '$lib/workspace/session.svelte';
  import content from '$lib/content/en.json';

  const { projects } = content;
</script>

<SiteHeader />
<main>
  <ProjectShelf title={projects.all} level={1} onnew={session.choose}>
    {#snippet aside()}
      <div>
        {#if library.cards.length}
          <Button variant="quiet" icon="download" onclick={library.backUp}>Back up</Button>
        {/if}
        <Button variant="quiet" icon="upload" onclick={library.restore}>Restore a backup</Button>
      </div>
    {/snippet}
    {library.loaded ? (library.cards.length ? projects.kept : projects.none) : ''}
  </ProjectShelf>
</main>

<style lang="scss">
  div {
    display: flex;
    flex-wrap: wrap;
    // The buttons' words, not their press areas, line up with the page.
    margin-inline: calc(-1 * var(--token-reference-spacing-4));
  }
</style>
