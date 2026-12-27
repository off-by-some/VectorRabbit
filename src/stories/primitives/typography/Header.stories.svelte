<script module lang="ts">
  import { defineMeta } from '@storybook/addon-svelte-csf';
  import Header from '$lib/components/primitives/typography/Header';
  const roles = ['heading', 'name', 'headline', 'title', 'chapter', 'hero'] as const;

  const { Story } = defineMeta({
    title: 'Primitives/Typography/Header',
    component: Header,
    tags: ['autodocs'],
    parameters: {
      docs: {
        description: {
          component:
            '`level` is its place in the outline; `role` is the job it does, which decides how it looks.',
        },
      },
    },
  });
</script>

<Story name="Sizes" asChild>
  {#each roles as role (role)}<Header {role}>Pixels in</Header><br />{/each}
</Story>
