export const clamp = (value: number, low: number, high: number) =>
  Math.min(Math.max(value, low), high);

export const plural = (count: number, one: string) =>
  `${count.toLocaleString('en')} ${one}${count === 1 ? '' : 's'}`;

export const fileSize = (bytes: number) =>
  bytes < 1e6 ? `${Math.max(1, Math.round(bytes / 1e3))} KB` : `${(bytes / 1e6).toFixed(1)} MB`;

const MINUTE = 60_000;
const DAY = 24 * 60 * MINUTE;

/** "Just now", "20 minutes ago", "Yesterday", "Tuesday", "December 14" */
export function timeAgo(then: number, now = Date.now()) {
  const minutes = Math.floor((now - then) / MINUTE);
  if (minutes < 1) return 'Just now';
  if (minutes < 60) return `${plural(minutes, 'minute')} ago`;

  const date = new Date(then);
  const days = Math.round((new Date(now).setHours(0, 0, 0, 0) - date.setHours(0, 0, 0, 0)) / DAY);
  if (days < 1) return `${plural(Math.floor(minutes / 60), 'hour')} ago`;
  if (days === 1) return 'Yesterday';
  if (days < 7) return date.toLocaleDateString('en', { weekday: 'long' });
  const thisYear = date.getFullYear() === new Date(now).getFullYear();
  return date.toLocaleDateString('en', {
    month: 'long',
    day: 'numeric',
    year: thisYear ? undefined : 'numeric',
  });
}

/** "holiday photo.final.jpg" -> "holiday photo.final" */
export const withoutExtension = (name: string) => name.replace(/\.[a-z\d]{2,5}$/i, '');

/** A name every file system accepts. */
export const fileStem = (name: string) =>
  name
    .replace(/[^\p{L}\p{N}._ -]+/gu, '-')
    .trim()
    .replace(/\s+/g, '-')
    .toLowerCase() || 'picture';
