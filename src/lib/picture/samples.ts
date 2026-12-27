export const SAMPLES = ['toucan', 'rocket', 'cupcake'] as const;
export type SampleName = (typeof SAMPLES)[number];

/** A sample drawing as a small, honest, pixelated PNG: something worth tracing. */
export async function samplePicture(name: SampleName): Promise<File> {
  const art = document.getElementById(name)!;
  const svg = `<svg xmlns="http://www.w3.org/2000/svg" width="480" height="360" viewBox="0 0 480 360">${art.innerHTML}</svg>`;
  const image = new Image();
  image.src = `data:image/svg+xml,${encodeURIComponent(svg)}`;
  await image.decode();

  const canvas = document.createElement('canvas');
  canvas.width = 480;
  canvas.height = 360;
  canvas.getContext('2d')!.drawImage(image, 0, 0);
  const blob = await new Promise<Blob | null>((done) => {
    canvas.toBlob(done);
  });
  return new File([blob!], `${name[0].toUpperCase()}${name.slice(1)}.png`, { type: 'image/png' });
}
