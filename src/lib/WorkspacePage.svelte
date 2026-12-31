<script lang="ts">
  import Button from '$lib/components/primitives/actions/Button';
  import IconButton from '$lib/components/primitives/actions/IconButton';
  import Workbench from '$lib/components/site/workspace/Workbench';
  import type { Step } from '$lib/projects/types';
  import { links, router } from '$lib/router.svelte';
  import { roomy } from '$lib/utils/viewport';
  import { session } from '$lib/workspace/session.svelte';
  import type { Workspace } from '$lib/workspace/workspace.svelte';

  type Props = { workspace: Workspace; step: Step };

  let { workspace, step }: Props = $props();
</script>

<svelte:head><title>{workspace.name} - VectorRabbit</title></svelte:head>

<Workbench
  {workspace}
  {step}
  onstep={(next) => router.go(links.work(workspace.id, next))}
  home={links.home}
>
  {#snippet actions()}
    {#if roomy.current}
      <Button variant="quiet" onclick={session.choose}>New picture</Button>
    {:else}
      <IconButton icon="plus" label="New picture" tip="none" onclick={session.choose} />
    {/if}
  {/snippet}
</Workbench>
