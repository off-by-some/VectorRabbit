<script lang="ts">
  import Button from '$lib/components/primitives/actions/Button';
  import Art from '$lib/components/primitives/media/Art';
  import Burrow from '$lib/components/site/landing/Burrow';
  import Chapter from '$lib/components/site/landing/Chapter';
  import CoatPicker from '$lib/components/site/landing/CoatPicker';
  import GroupCard from '$lib/components/site/landing/GroupCard';
  import Hero from '$lib/components/site/landing/Hero';
  import MeadowWalk from '$lib/components/site/landing/MeadowWalk';
  import PictureChooser from '$lib/components/site/landing/PictureChooser';
  import PieceCard from '$lib/components/site/landing/PieceCard';
  import RabbitFace from '$lib/components/site/landing/RabbitFace';
  import RabbitGroups from '$lib/components/site/landing/RabbitGroups';
  import RabbitPieces from '$lib/components/site/landing/RabbitPieces';
  import SizeCompare from '$lib/components/site/landing/SizeCompare';
  import VanRide from '$lib/components/site/landing/VanRide';
  import NavLink from '$lib/components/site/page/NavLink';
  import SiteFooter from '$lib/components/site/page/SiteFooter';
  import SiteHeader from '$lib/components/site/page/SiteHeader';
  import ProjectShelf from '$lib/components/site/projects/ProjectShelf';
  import content from '$lib/content/en.json';
  import { StoryRabbit } from '$lib/landing/story.svelte';
  import { library } from '$lib/projects/library.svelte';
  import { links } from '$lib/router.svelte';
  import { session } from '$lib/workspace/session.svelte';

  const { nav, repo, hero, chooser, size, colors, pieces, groups, browser, ending, burrow } =
    content;
  const { projects, footer } = content;
  const count = $derived(library.cards.length);

  // The page is about one rabbit. What is done to it in one chapter shows in all the others.
  const rabbit = new StoryRabbit();
</script>

<SiteHeader>
  {#if count}
    <NavLink href="#recent">{projects.recent}</NavLink>
  {:else}
    <NavLink href="#size">{nav.features}</NavLink>
  {/if}
  <NavLink href={repo}>{nav.repo}</NavLink>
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

  <SizeCompare id="size" {rabbit} {...size} />
  <Chapter tone="highlight" {...colors}>
    {#snippet tool()}<CoatPicker {rabbit} />{/snippet}
    <div class="whole">
      <RabbitFace look={rabbit.look} pieces={rabbit.pieces} label="Your rabbit" />
    </div>
  </Chapter>
  <Chapter tone="inverse" flip {...pieces}>
    {#snippet tool()}<PieceCard {rabbit} />{/snippet}
    <RabbitPieces {rabbit} />
  </Chapter>
  <Chapter tone="highlight" {...groups}>
    {#snippet tool()}<GroupCard {rabbit} />{/snippet}
    <RabbitGroups {rabbit} />
  </Chapter>
  <Chapter tone="raised" flip title={browser.title} text={browser.text}>
    {#snippet tool()}
      <div class="source">
        <Button variant="soft" size="lg" icon="compare" href={repo}>{browser.source}</Button>
      </div>
    {/snippet}
    <Art name="laptop" height="var(--token-feature-landing-laptop)" />
  </Chapter>
  <VanRide {rabbit} title={ending.title} text={ending.text}>
    <Button size="xl" icon="up" onclick={session.choose}>{chooser.choose}</Button>
    <Button size="xl" variant="raised" onclick={rabbit.save}>{ending.save}</Button>
  </VanRide>
  <Burrow {rabbit} {...burrow} />
</main>
<SiteFooter {...footer} href="{repo}/blob/main/LICENSE">
  {#snippet mark()}<RabbitFace look={rabbit.look} pieces={rabbit.pieces} />{/snippet}
</SiteFooter>

<style lang="scss">
  .whole {
    inline-size: 100%;
    block-size: var(--token-feature-rabbit-whole);
  }

  .source {
    display: flex;
    justify-content: var(--token-feature-landing-align);
  }
</style>
