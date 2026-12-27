<script lang="ts">
  import Button from '$lib/components/primitives/actions/Button';
  import ProgressBar from '$lib/components/primitives/status/ProgressBar';
  import Card from '$lib/components/primitives/surfaces/Card';

  type Props = {
    /** Null when nothing is running and the picture still needs tracing. */
    progress: { label: string; part: number } | null;
    problem: string;
    onstop: () => void;
    onstart: () => void;
  };

  let { progress, problem, onstop, onstart }: Props = $props();
</script>

<div class="trace-progress">
  <Card padding="md" role="group" aria-label="Tracing">
    <ProgressBar label="Tracing" value={progress?.part ?? 0} />
    <div class="trace-progress__row">
      <span role="status">{progress?.label ?? (problem || 'Not traced yet')}</span>
      {#if progress}
        <Button variant="quiet" onclick={onstop}>Stop</Button>
      {:else}
        <Button onclick={onstart}>Trace</Button>
      {/if}
    </div>
  </Card>
</div>

<style lang="scss">
  @use 'lib/components/primitives/root' as root;

  .trace-progress {
    @include root.enter;

    inline-size: min(25rem, 100%);
    margin-block-end: var(--token-reference-spacing-4);
  }

  .trace-progress__row {
    display: flex;
    align-items: center;
    justify-content: space-between;
    gap: var(--token-reference-spacing-3);
    margin-block-start: var(--token-reference-spacing-2);
    padding-inline-start: var(--token-reference-spacing-2);
    font-size: var(--token-theme-type-emphasis);
    font-weight: var(--token-reference-typography-weight-bold);
  }
</style>
