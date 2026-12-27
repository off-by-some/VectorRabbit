<script module lang="ts">
  import { defineMeta } from '@storybook/addon-svelte-csf';
  import ProjectCard from '$lib/components/site/projects/ProjectCard';
  const nothing = () => {};
  const card = {
    id: 'example',
    name: 'Toucan',
    updated: Date.now() - 1_200_000,
    step: 'edit',
    cover: null,
    color: '#7ed3c4',
    opaque: true,
  } as const;

  const { Story } = defineMeta({
    title: 'Site/Projects/ProjectCard',
    component: ProjectCard,
    tags: ['autodocs'],
    parameters: {
      docs: {
        description: { component: 'A project as a little book, in its own picture’s color.' },
      },
    },
  });
</script>

<Story name="Default" asChild>
  <div style="max-width: 16rem">
    <ProjectCard {card} onduplicate={nothing} onremove={nothing} />
  </div>
</Story>
