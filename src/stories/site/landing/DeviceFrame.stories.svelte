<script module lang="ts">
  import { defineMeta } from '@storybook/addon-svelte-csf';
  import DeviceFrame from '$lib/components/site/landing/DeviceFrame';

  const { Story } = defineMeta({
    title: 'Site/Landing/DeviceFrame',
    component: DeviceFrame,
    tags: ['autodocs'],
    parameters: {
      docs: {
        description: {
          component:
            'A computer or a phone with something real on its screen, laid out full size and shown small.',
        },
      },
    },
  });
</script>

<Story name="Laptop" asChild>
  <DeviceFrame device="laptop"><p>As wide as a real one in here.</p></DeviceFrame>
</Story>

<Story name="Phone" asChild>
  <DeviceFrame device="phone"><p>As wide as a real one in here.</p></DeviceFrame>
</Story>
