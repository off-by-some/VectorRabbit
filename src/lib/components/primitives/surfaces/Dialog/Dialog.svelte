<script lang="ts">
  import Button from '$lib/components/primitives/actions/Button';
  import Header from '$lib/components/primitives/typography/Header';

  /** A question with two answers. Escape and the backdrop both mean no. */
  type Props = {
    open: boolean;
    title: string;
    message?: string;
    yes: string;
    no?: string;
    onanswer: (yes: boolean) => void;
  };

  let { open, title, message, yes, no = 'Cancel', onanswer }: Props = $props();

  let dialog: HTMLDialogElement | undefined = $state();

  $effect(() => {
    if (open) dialog?.showModal();
    else dialog?.close();
  });
</script>

<dialog
  bind:this={dialog}
  aria-label={title}
  oncancel={() => onanswer(false)}
  onpointerdown={(event) => event.target === dialog && onanswer(false)}
>
  <div class="dialog">
    <Header>{title}</Header>
    {#if message}<p>{message}</p>{/if}
    <div class="dialog__answers">
      <Button variant="quiet" onclick={() => onanswer(false)}>{no}</Button>
      <Button onclick={() => onanswer(true)}>{yes}</Button>
    </div>
  </div>
</dialog>

<style lang="scss">
  @use 'lib/components/primitives/root' as root;

  dialog {
    --dialog-width: 26rem;

    margin: auto;
    inline-size: min(var(--dialog-width), calc(100% - var(--token-reference-spacing-8)));
    border-radius: var(--token-reference-radius-xl);
    background: var(--token-theme-color-surface-raised);
    color: inherit;

    &[open] {
      @include root.enter(0.75rem);
    }

    &::backdrop {
      background: var(--token-theme-color-surface-scrim);
    }
  }

  .dialog {
    display: grid;
    gap: var(--token-reference-spacing-3);
    padding: var(--token-reference-spacing-6);
  }

  .dialog__answers {
    display: flex;
    justify-content: flex-end;
    gap: var(--token-reference-spacing-2);
    margin-block-start: var(--token-reference-spacing-2);
  }
</style>
