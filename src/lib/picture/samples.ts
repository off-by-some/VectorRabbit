import { makeCanvas } from './picture';

export const SAMPLES = ['toucan', 'sailboat', 'rocket', 'cupcake'] as const;
export type SampleName = (typeof SAMPLES)[number];

/** A sample drawing as a small, honest, pixelated PNG: something worth tracing. */
export async function samplePicture(name: SampleName): Promise<File> {
  const art = document.getElementById(name)!;
  const svg = `<svg xmlns="http://www.w3.org/2000/svg" width="1920" height="1440" viewBox="0 0 480 360">${art.innerHTML}</svg>`;
  const image = new Image();
  image.src = `data:image/svg+xml,${encodeURIComponent(svg)}`;
  await image.decode();

  // Browsers draw curved edges roughly. Drawn large and halved twice, they come out true.
  let drawn: HTMLImageElement | HTMLCanvasElement = image;
  let canvas!: HTMLCanvasElement;
  for (const times of [4, 2, 1]) {
    canvas = makeCanvas(480 * times, 360 * times);
    canvas.getContext('2d')!.drawImage(drawn, 0, 0, canvas.width, canvas.height);
    drawn = canvas;
  }
  const blob = await new Promise<Blob | null>((done) => {
    canvas.toBlob(done);
  });
  return new File([blob!], `${name[0].toUpperCase()}${name.slice(1)}.png`, { type: 'image/png' });
}
