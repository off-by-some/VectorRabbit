<script lang="ts">
  import Icon from '$lib/components/primitives/media/Icon';
  import type { Step } from '$lib/projects/types';
  import { links } from '$lib/router.svelte';

  type Props = {
    id: string;
    step: Step;
    /** Editing and exporting wait for the first trace. */
    ready: boolean;
  };

  let { id, step, ready }: Props = $props();

  const STEPS = [
    { step: 'trace', label: 'Trace' },
    { step: 'edit', label: 'Edit' },
    { step: 'export', label: 'Export' },
  ] as const;
</script>

<nav aria-label="Steps">
  {#each STEPS as item (item.step)}
    <a
      href={ready || item.step === 'trace' ? links.work(id, item.step) : undefined}
      aria-current={item.step === step ? 'step' : undefined}
      aria-disabled={!ready && item.step !== 'trace'}
    >
      <Icon name="step-{item.step}" size={18} />{item.label}
    </a>
  {/each}
</nav>

<style lang="scss">
  @use 'lib/components/primitives/root' as root;

  nav {
    display: grid;
    grid-template-columns: repeat(3, minmax(0, 1fr));
    gap: var(--token-reference-spacing-1);
    padding: var(--token-reference-spacing-1);
    border-radius: var(--token-reference-radius-xl);
    background: var(--token-feature-steps-tray);
  }

  a {
    @include root.control;

    --icon: var(--token-theme-color-icon-idle);

    display: flex;
    align-items: center;
    justify-content: center;
    gap: var(--token-reference-spacing-2);
    padding-inline: clamp(0.25rem, 4%, var(--token-reference-spacing-5));
    transition: background-color var(--token-reference-motion-duration-fast);

    &[aria-current] {
      --icon: var(--token-theme-color-accent);

      background: var(--token-feature-steps-current);
      color: var(--token-feature-steps-current-text);
    }

    &[aria-disabled='true'] {
      color: var(--token-theme-color-text-secondary);
    }

    :global(svg) {
      color: var(--icon);
    }
  }
</style>
