<script module lang="ts">
  import { defineMeta } from '@storybook/addon-svelte-csf';
  import TraceProgress from '$lib/components/site/trace/TraceProgress';
  const nothing = () => {};

  const { Story } = defineMeta({
    title: 'Site/Trace/TraceProgress',
    component: TraceProgress,
    tags: ['autodocs'],
    parameters: {
      docs: { description: { component: 'What the tracer is doing, and how to stop it.' } },
    },
  });
</script>

<Story name="Working" asChild>
  <div style="max-width: 26rem">
    <div style="position: relative; height: 10rem">
      <TraceProgress
        progress={{ label: 'Finding the curves…', part: 0.62 }}
        problem=""
        onstop={nothing}
        onstart={nothing}
      />
    </div>
  </div>
</Story>

<Story name="Stopped" asChild>
  <div style="max-width: 26rem">
    <div style="position: relative; height: 10rem">
      <TraceProgress progress={null} problem="" onstop={nothing} onstart={nothing} />
    </div>
  </div>
</Story>
