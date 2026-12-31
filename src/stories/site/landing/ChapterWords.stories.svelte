<script module lang="ts">
  import { defineMeta } from '@storybook/addon-svelte-csf';
  import ChapterWords from '$lib/components/site/landing/ChapterWords';
  import content from '$lib/content/en.json';

  const { Story } = defineMeta({
    title: 'Site/Landing/ChapterWords',
    component: ChapterWords,
    tags: ['autodocs'],
    parameters: {
      docs: {
        description: {
          component: 'A title and the sentence under it, the same way in every part of the page.',
        },
      },
    },
  });

  const { start, ending } = content;
</script>

<Story name="Default" asChild>
  <ChapterWords title={start.title} text={start.text} />
</Story>

<Story name="Centered" asChild>
  <ChapterWords title={start.title} text={start.text} align="center" />
</Story>

<Story name="Two lines" asChild>
  <ChapterWords title={ending.title} text={ending.text} />
</Story>
