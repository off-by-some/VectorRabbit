<script lang="ts">
  import Button from '$lib/components/primitives/actions/Button';
  import Art from '$lib/components/primitives/media/Art';
  import { SAMPLES, type SampleName } from '$lib/picture/samples';

  type Props = {
    copy: { choose: string; drop: string; samples: string };
    onchoose: () => void;
    onsample: (name: SampleName) => void;
  };

  let { copy, onchoose, onsample }: Props = $props();
</script>

<div class="picture-chooser">
  <Button size="xl" icon="up" onclick={onchoose}>{copy.choose}</Button>
  <p class="picture-chooser__drop">{copy.drop}</p>
  <p class="picture-chooser__rule">{copy.samples}</p>
  <div class="picture-chooser__samples">
    {#each SAMPLES as name (name)}
      <button type="button" aria-label="Try the {name}" onclick={() => onsample(name)}>
        <Art {name} />
      </button>
    {/each}
  </div>
</div>

<style lang="scss">
  .picture-chooser {
    display: grid;
    grid-template-columns: minmax(0, 1fr);
    gap: var(--token-reference-spacing-4);
    padding: var(--token-reference-spacing-5);
    border-radius: var(--token-reference-radius-xl);
    background: var(--token-theme-color-surface-raised);
    color: var(--token-theme-color-text-secondary);
    text-align: center;
  }

  // Nothing to drop with a finger.
  .picture-chooser__drop {
    font-size: var(--token-theme-type-detail);

    @media (hover: none) {
      display: none;
    }
  }

  .picture-chooser__rule {
    display: flex;
    align-items: center;
    gap: var(--token-reference-spacing-3);
    font-size: var(--token-theme-type-detail);

    &::before,
    &::after {
      content: '';
      flex: 1;
      block-size: 1px;
      background: var(--token-theme-color-border-default);
    }
  }

  .picture-chooser__samples {
    display: grid;
    grid-template-columns: repeat(4, minmax(0, 1fr));
    gap: var(--token-reference-spacing-2);
  }

  button {
    aspect-ratio: 4 / 3;
    border-radius: var(--token-reference-radius-sm);
    overflow: hidden;
    transition: transform var(--token-reference-motion-duration-normal)
      var(--token-reference-motion-easing-spring);

    &:hover {
      transform: translateY(-0.375rem) rotate(-1.5deg);
    }
  }
</style>
