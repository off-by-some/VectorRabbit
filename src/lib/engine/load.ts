let ready: Promise<WebAssembly.Module> | undefined;

async function packed(): Promise<BodyInit> {
  if (import.meta.env.DEV) return (await fetch('/engine')).arrayBuffer();

  // It is the last thing in the file, so a very quick visitor can get here before it does.
  if (document.readyState === 'loading') {
    await new Promise((done) => {
      document.addEventListener('DOMContentLoaded', done, { once: true });
    });
  }
  const text = document.getElementById('engine')?.textContent ?? '';
  return Uint8Array.from(atob(text), (letter) => letter.charCodeAt(0));
}

/** The tracer, unpacked and compiled the first time it is needed. */
export function loadEngine() {
  ready ??= packed()
    .then((bytes) => new Response(bytes).body!.pipeThrough(new DecompressionStream('deflate-raw')))
    .then((stream) => new Response(stream).arrayBuffer())
    .then((wasm) => WebAssembly.compile(wasm));
  ready.catch(() => (ready = undefined));
  return ready;
}
