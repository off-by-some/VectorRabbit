interface Notice {
  text: string;
  action?: { label: string; run: () => void };
}

/** One short message at a time, anywhere on the site. */
class Notices {
  current = $state.raw<Notice | null>(null);
  #timer = 0;

  show(text: string, action?: Notice['action']) {
    clearTimeout(this.#timer);
    this.current = { text, action };
    this.#timer = window.setTimeout(this.clear, action ? 8000 : 5000);
  }
  clear = () => {
    this.current = null;
  };
}

export const notices = new Notices();
