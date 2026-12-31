<script lang="ts">
  import { matrixOf, type Gradient } from '$lib/editing/gradient';
  import { headMoved, outlineOf, type Pose } from '$lib/landing/gait';
  import { BODY, type Look, type Painted } from '$lib/landing/look';

  /**
   * The rabbit from the side, for inside an SVG that says where he is. Each part of him is painted
   * like a shape of the one in the picture, and a shape that was hidden there isn't drawn here.
   */
  type Props = { look: Look; pose: Pose };

  let { look, pose }: Props = $props();

  const id = $props.id();
  const head = $derived(headMoved(pose));

  const nameOf = (shape: string) => `${id}-${shape.replaceAll(' ', '-')}`;
  const isGradient = (
    one: [string, Painted],
  ): one is [string, { paint: Gradient; box: Painted['box'] }] => typeof one[1].paint !== 'string';
  const gradients = $derived([...look.paints].filter(isGradient));
  const fillOf = (shape: string) => {
    const paint = look.paints.get(shape)?.paint ?? 'none';
    return typeof paint === 'string' ? paint : `url(#${nameOf(shape)})`;
  };
  const worn = $derived(look.worn.filter(({ of }) => look.paints.has(of)));

  /** From the box a shape is in to a box of one by one, which any other shape can fill. */
  const boxed = ([left, top, right, bottom]: Painted['box']) => {
    const [width, height] = [right - left, bottom - top];
    return `matrix(${1 / width} 0 0 ${1 / height} ${-left / width} ${-top / height})`;
  };
</script>

<defs>
  {#each gradients as [shape, { paint, box }] (shape)}
    {#snippet stops()}
      {#each paint.stops as { at, color, opacity }, i (i)}
        <stop offset={at} stop-color={color} stop-opacity={opacity} />
      {/each}
    {/snippet}
    {#if paint.kind === 'straight'}
      <linearGradient
        id={nameOf(shape)}
        x1={paint.from[0]}
        y1={paint.from[1]}
        x2={paint.to[0]}
        y2={paint.to[1]}
        gradientTransform={boxed(box)}
      >
        {@render stops()}
      </linearGradient>
    {:else}
      <radialGradient
        id={nameOf(shape)}
        cx="0"
        cy="0"
        r="1"
        gradientTransform="{boxed(box)} matrix({matrixOf(paint).join(' ')})"
      >
        {@render stops()}
      </radialGradient>
    {/if}
  {/each}
</defs>

{#snippet onHead(painted: boolean)}
  <g transform="translate({head.x} {head.y})">
    {#each worn as { of, d } (of)}<path {d} fill={painted ? fillOf(of) : undefined} />{/each}
  </g>
{/snippet}

<g class="edge">
  <path d={outlineOf(pose, 'fur')} />
  {@render onHead(false)}
</g>
{#each BODY as { part, of } (part)}<path d={outlineOf(pose, part)} fill={fillOf(of)} />{/each}
{@render onHead(true)}

<style lang="scss">
  // Around all of him, as around the rabbit in the picture.
  .edge {
    fill: var(--token-theme-color-art-paper);
    stroke: var(--token-theme-color-art-paper);
    stroke-width: 44;
    stroke-linejoin: round;
  }
</style>
