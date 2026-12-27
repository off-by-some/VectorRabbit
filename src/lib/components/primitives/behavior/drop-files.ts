interface DropFilesOptions {
  onhover: (over: boolean) => void;
  onfile: (file: File) => void;
}

const picture = (files?: FileList | null) =>
  [...(files ?? [])].find((file) => file.type.startsWith('image/'));

/** Pictures dropped or pasted anywhere on the page. */
export function dropFiles({ onhover, onfile }: DropFilesOptions) {
  const stop = new AbortController();
  const { signal } = stop;
  const hasFiles = (event: DragEvent) => event.dataTransfer?.types.includes('Files');

  addEventListener('dragenter', (event) => hasFiles(event) && onhover(true), { signal });
  addEventListener('dragleave', (event) => !event.relatedTarget && onhover(false), { signal });
  addEventListener('dragover', (event) => hasFiles(event) && event.preventDefault(), { signal });
  addEventListener(
    'drop',
    (event) => {
      if (!hasFiles(event)) return;
      event.preventDefault();
      onhover(false);
      const file = picture(event.dataTransfer?.files) ?? event.dataTransfer?.files[0];
      if (file) onfile(file);
    },
    { signal },
  );
  addEventListener(
    'paste',
    (event) => {
      const file = picture(event.clipboardData?.files);
      if (!file) return;
      event.preventDefault();
      onfile(file);
    },
    { signal },
  );
  return () => stop.abort();
}
