<script lang="ts">
  import IconButton from '$lib/components/primitives/actions/IconButton';
  import Icon, { type IconName } from '$lib/components/primitives/media/Icon';

  type Props = {
    label: string;
    items: { label: string; icon: IconName; run: () => void }[];
  };

  let { label, items }: Props = $props();

  let open = $state(false);
  let root: HTMLElement | undefined = $state();

  function onkeydown(event: KeyboardEvent) {
    if (!open || event.key !== 'Escape') return;
    open = false;
    root?.querySelector('button')?.focus();
  }
</script>

<svelte:window
  onpointerdown={(event) => {
    if (open && !root?.contains(event.target as Node)) open = false;
  }}
/>

<!-- svelte-ignore a11y_no_static_element_interactions -->
<div class="menu" bind:this={root} {onkeydown}>
  <IconButton icon="more" {label} tip="none" aria-expanded={open} onclick={() => (open = !open)} />
  {#if open}
    <ul>
      {#each items as item (item.label)}
        <li>
          <button
            type="button"
            onclick={() => {
              open = false;
              item.run();
            }}
          >
            <Icon name={item.icon} size={18} />{item.label}
          </button>
        </li>
      {/each}
    </ul>
  {/if}
</div>

<style lang="scss">
  @use 'lib/components/primitives/root' as root;

  .menu {
    position: relative;
  }

  ul {
    @include root.enter;

    position: absolute;
    z-index: var(--token-reference-layer-overlay);
    inset-inline-end: 0;
    inset-block-end: 100%;
    min-inline-size: 10rem;
    padding: var(--token-reference-spacing-1);
    border-radius: var(--token-reference-radius-xl);
    background: var(--token-theme-color-surface-raised);
    box-shadow: var(--token-theme-shadow-floating);
  }

  li button {
    @include root.control;

    display: flex;
    align-items: center;
    gap: var(--token-reference-spacing-3);
    inline-size: 100%;
    padding-inline: var(--token-reference-spacing-3);

    @include root.hover {
      background: var(--token-theme-color-surface-hover);
    }
  }
</style>
