<script lang="ts">
  import { onMount } from 'svelte';
  import Button from '$lib/components/primitives/actions/Button';
  import Panel from '$lib/components/primitives/layout/Panel';
  import PanelSection from '$lib/components/primitives/layout/PanelSection';
  import Header from '$lib/components/primitives/typography/Header';
  import FormatPicker from '$lib/components/site/export/FormatPicker';
  import PeekingRabbit from '$lib/components/site/export/PeekingRabbit';
  import SizePicker, {
    type SizeName,
  } from '$lib/components/site/export/SizePicker/SizePicker.svelte';
  import StageLayer from '$lib/components/site/workspace/StageLayer';
  import StageNote from '$lib/components/site/workspace/StageNote';
  import { notices } from '$lib/notices.svelte';
  import { download, makeFile, svgAt, type Format } from '$lib/picture/export';
  import { fileSize, fileStem, plural } from '$lib/utils/format';
  import type { Stage } from '$lib/workspace/stage.svelte';
  import type { Workspace } from '$lib/workspace/workspace.svelte';

  type Props = { workspace: Workspace; stage: Stage };

  let { workspace, stage }: Props = $props();

  const NAMES = { svg: 'SVG', png: 'PNG', jpg: 'JPG', webp: 'WebP' };

  let format = $state<Format>('svg');
  let size = $state<SizeName>('original');
  let custom = $state(1200);
  let done = $state<'saved' | 'copied' | null>(null);
  let bytes = $state(0);
  let busy = $state(false);

  const { camera } = $derived(stage);
  const { picture } = $derived(workspace);
  const vector = $derived(workspace.vector!);
  const width = $derived(
    {
      original: picture.width,
      double: picture.width * 2,
      '4k': Math.round((3840 * picture.width) / Math.max(picture.width, picture.height)),
      custom,
    }[size],
  );
  const height = $derived(Math.max(1, Math.round((width * picture.height) / picture.width)));
  const file = $derived(`${fileStem(workspace.name)}.${format}`);

  const words = $derived(
    done === 'saved'
      ? { title: 'Saved!', text: `${file} is in your downloads, ${fileSize(bytes)}` }
      : done === 'copied'
        ? { title: 'Copied!', text: 'Paste the SVG code wherever you need it' }
        : { title: 'All traced!', text: 'Choose a format and your picture is ready to go' },
  );

  $effect.pre(() => {
    stage.behave({ vector });
  });

  // The whole picture, however far in the last step was.
  onMount(() => {
    if (!camera.fits) camera.fit();
  });

  async function save() {
    busy = true;
    try {
      const blob = await makeFile(vector, format, width, height);
      download(blob, file);
      bytes = blob.size;
      done = 'saved';
    } catch (error) {
      notices.show((error as Error).message);
    }
    busy = false;
  }

  async function copy() {
    try {
      await navigator.clipboard.writeText(svgAt(vector, width, height));
      done = 'copied';
    } catch {
      notices.show('The browser blocked copying. Save the SVG instead.');
    }
  }
</script>

<StageLayer {camera}>
  <div
    class="frame"
    style:left="{camera.left}px"
    style:top="{camera.top}px"
    style:width="{camera.right - camera.left}px"
    style:height="{camera.bottom - camera.top}px"
  ></div>
  {#snippet caption()}
    <div class="title" role="status"><Header level={1} role="headline">{words.title}</Header></div>
    <PeekingRabbit />
  {/snippet}
  {#snippet bottom()}<StageNote>{words.text}</StageNote>{/snippet}
</StageLayer>

<Panel label="Export settings">
  <FormatPicker
    value={format}
    onchange={(next) => {
      format = next;
      done = null;
    }}
  />
  <SizePicker
    value={size}
    {width}
    {height}
    note={format === 'svg'
      ? 'An SVG stays sharp at any size. This is just how big it opens.'
      : 'Need it bigger later? Save an SVG too.'}
    onchange={(next) => {
      size = next;
      done = null;
    }}
    onwidth={(next) => (custom = next)}
  />
  {#if format === 'svg'}
    <PanelSection title="Code">
      <Button variant="soft" onclick={copy}>Copy the SVG code</Button>
    </PanelSection>
  {/if}
  {#snippet facts()}
    <span>{plural(vector.shapes, 'shape')}</span>
    <span>{width.toLocaleString('en')} × {height.toLocaleString('en')}</span>
  {/snippet}
  {#snippet action()}
    <Button size="lg" icon="download" disabled={busy} onclick={save}>
      {busy ? 'Getting it ready…' : done === 'saved' ? 'Save again' : `Save ${NAMES[format]}`}
    </Button>
  {/snippet}
</Panel>

<style lang="scss">
  $mat: 0.5rem;

  // A mat around the picture, which itself stays exactly where it was.
  .frame {
    position: absolute;
    box-shadow: 0 0 0 $mat var(--token-theme-color-surface-raised);
  }

  .title {
    margin-block-end: calc(#{$mat} + var(--token-reference-spacing-3));
  }

  .title + :global(*) {
    margin-block-end: $mat;
  }
</style>
