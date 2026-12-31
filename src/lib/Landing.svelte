<script lang="ts">
  import Button from '$lib/components/primitives/actions/Button';
  import Band from '$lib/components/primitives/layout/Band';
  import ToolCard from '$lib/components/primitives/surfaces/ToolCard';
  import ColorEditor from '$lib/components/site/color/ColorEditor';
  import SwatchGrid from '$lib/components/site/color/SwatchGrid';
  import FillTools from '$lib/components/site/edit/FillTools';
  import GradientHandles from '$lib/components/site/edit/GradientHandles';
  import GroupList from '$lib/components/site/edit/GroupList';
  import Burrow from '$lib/components/site/landing/Burrow';
  import Chapter from '$lib/components/site/landing/Chapter';
  import ChapterWords from '$lib/components/site/landing/ChapterWords';
  import EditorDemo from '$lib/components/site/landing/EditorDemo';
  import Hero from '$lib/components/site/landing/Hero';
  import MeadowWalk from '$lib/components/site/landing/MeadowWalk';
  import PictureChooser from '$lib/components/site/landing/PictureChooser';
  import RabbitPicture from '$lib/components/site/landing/RabbitPicture';
  import RabbitStage from '$lib/components/site/landing/RabbitStage';
  import SizeCompare from '$lib/components/site/landing/SizeCompare';
  import Tiles from '$lib/components/site/landing/Tiles';
  import VanRide from '$lib/components/site/landing/VanRide';
  import NavLink from '$lib/components/site/page/NavLink';
  import SiteFooter from '$lib/components/site/page/SiteFooter';
  import SiteHeader from '$lib/components/site/page/SiteHeader';
  import ProjectShelf from '$lib/components/site/projects/ProjectShelf';
  import content from '$lib/content/en.json';
  import { PAINTS, PALETTES, RABBITS } from '$lib/landing/pictures';
  import { drawingOf, StoryRabbit } from '$lib/landing/story.svelte';
  import { library } from '$lib/projects/library.svelte';
  import { links } from '$lib/router.svelte';
  import type { Editor } from '$lib/workspace/editor.svelte';
  import { session } from '$lib/workspace/session.svelte';

  const { nav, repo, hero, chooser, start, size, colors, groups, depth, browser } = content;
  const { ending, burrow, projects, footer } = content;
  const count = $derived(library.cards.length);

  // The page is about one rabbit. What is done to it in one chapter shows in all the others.
  const story = new StoryRabbit();
  const editors = $derived(story.editors);

  const undo = $derived(story.canUndo ? story.undo : undefined);

  /** Which of the paints it all has, if it is one. */
  const paintIn = ({ even, color }: Editor) =>
    even ? PAINTS.findIndex(({ hex }) => hex.toLowerCase() === color.toLowerCase()) : -1;
</script>

<SiteHeader>
  {#if count}
    <NavLink href="#recent">{nav.projects}</NavLink>
  {:else}
    <NavLink href="#start">{nav.features}</NavLink>
  {/if}
  <NavLink href={repo} icon="github">{nav.repo}</NavLink>
</SiteHeader>
<main>
  <Hero {...hero}>
    <PictureChooser copy={chooser} onchoose={session.choose} onsample={session.trySample} />
  </Hero>
  <MeadowWalk />

  {#if count}
    <ProjectShelf title={projects.recent} limit={4}>
      {#snippet aside()}<NavLink href={links.projects}>See all {count}</NavLink>{/snippet}
      {projects.kept}
      <NavLink onclick={library.backUp}>Back them up</NavLink>
    </ProjectShelf>
  {/if}

  <Band id="start" tone="raised" height="short">
    <div class="start">
      <ChapterWords title={start.title} text={start.text} align="center" />
      <Tiles
        label={start.choose}
        size="large"
        items={RABBITS}
        chosen={story.rabbit}
        onpick={story.start}
      >
        {#snippet children(rabbit)}<RabbitPicture {...drawingOf(rabbit)} drawn="pixels" />{/snippet}
      </Tiles>
    </div>
  </Band>

  <SizeCompare id="size" {...story.drawing} {...size} />

  <Chapter tone="inverse" height="tall" pictureSide="left" {...groups}>
    {#snippet picture()}
      <RabbitStage editor={editors.group} nameOf={story.nameOf} onundo={undo} />
    {/snippet}
    <ToolCard title={story.titleOf(editors.group)}>
      {#snippet actions()}
        <Button icon="group" aria-disabled={!editors.group.canGroup} onclick={story.join}>
          Group
        </Button>
        <Button
          icon="ungroup"
          variant="soft"
          aria-disabled={!editors.group.canUngroup}
          onclick={editors.group.ungroup}
        >
          Ungroup
        </Button>
      {/snippet}
      <div class="groups">
        <GroupList editor={editors.group} />
        {#if story.tag}<p>{groups.tag} <strong>&lt;g id="{story.tag}"&gt;</strong></p>{/if}
      </div>
    </ToolCard>
  </Chapter>

  <Chapter tone="highlight" height="tall" title={colors.title} text={colors.text}>
    {#snippet picture()}
      <RabbitStage editor={editors.color} nameOf={story.nameOf} onundo={undo} />
    {/snippet}
    <Tiles label={colors.palettes} items={PALETTES} chosen={story.palette} onpick={story.wear}>
      {#snippet children(palette)}
        <RabbitPicture {...drawingOf(story.rabbit, palette)} />
      {/snippet}
    </Tiles>
    <ToolCard title={story.titleOf(editors.color)}>
      {#snippet actions()}
        <ColorEditor
          color={editors.color.color}
          mixed={editors.color.mixed}
          disabled={!editors.color.picked.size}
          onmix={(hex) => editors.color.tryColor(hex)}
          onset={(hex) => editors.color.useColor(hex)}
        />
      {/snippet}
      <SwatchGrid
        layout="row"
        colors={PAINTS}
        chosen={paintIn(editors.color)}
        disabled={!editors.color.picked.size}
        onpick={(i) => editors.color.useColor(PAINTS[i].hex)}
      />
    </ToolCard>
  </Chapter>

  <Chapter tone="inverse" height="tall" pictureSide="left" title={depth.title} text={depth.text}>
    {#snippet picture()}
      <RabbitStage editor={editors.depth} nameOf={story.nameOf} onundo={undo}>
        {#snippet children(camera)}<GradientHandles editor={editors.depth} {camera} />{/snippet}
      </RabbitStage>
    {/snippet}
    <ToolCard title={story.titleOf(editors.depth)}>
      <div class="fill">
        {#if editors.depth.even}<FillTools editor={editors.depth} stacked />
        {:else}<p>{editors.depth.picked.size ? depth.mixed : depth.none}</p>{/if}
      </div>
      <SwatchGrid
        layout="row"
        colors={PAINTS}
        chosen={paintIn(editors.depth)}
        disabled={!editors.depth.picked.size}
        onpick={(i) => editors.depth.useColor(PAINTS[i].hex)}
        mixer={{
          onmix: (hex) => editors.depth.tryColor(hex),
          onmixed: () => editors.depth.settle(),
        }}
      />
    </ToolCard>
  </Chapter>

  <Chapter
    tone="raised"
    height="short"
    pictureSide="left"
    title={browser.title}
    text={browser.text}
  >
    {#snippet picture()}<EditorDemo rabbit={story.copy} />{/snippet}
    <Button variant="soft" size="lg" icon="compare" href={repo}>{browser.source}</Button>
  </Chapter>

  <VanRide title={ending.title} text={ending.text}>
    {#snippet picture()}<RabbitPicture {...story.drawing} />{/snippet}
    <Button size="xl" icon="picture" trailing onclick={session.choose}>{chooser.choose}</Button>
    <Button size="xl" variant="raised" icon="download" trailing onclick={story.save}>
      {ending.save}
    </Button>
  </VanRide>
  <Burrow look={story.look} {...burrow} />
</main>
<SiteFooter {...footer} href="{repo}/blob/main/LICENSE">
  {#snippet mark()}<RabbitPicture {...story.drawing} />{/snippet}
</SiteFooter>

<style lang="scss">
  .start {
    display: grid;
    align-content: start;
    gap: var(--token-reference-spacing-8);
  }

  // Tall enough for the usual steps, so the page holds still.
  .groups {
    display: grid;
    align-content: start;
    min-block-size: 13rem;
    padding: var(--token-reference-spacing-1) var(--token-reference-spacing-2) 0;
    border-block-start: 1px solid var(--token-theme-color-border-default);
  }

  // As tall whatever is selected.
  .fill {
    display: grid;
    align-items: center;
    min-block-size: 5.75rem;
  }

  .fill p {
    padding-inline: var(--token-reference-spacing-2);
    color: var(--token-theme-color-text-secondary);
    font-size: var(--token-theme-type-detail);
  }

  .groups p {
    padding-block: var(--token-reference-spacing-2);
    color: var(--token-theme-color-text-secondary);
    font-size: var(--token-theme-type-detail);
  }
</style>
