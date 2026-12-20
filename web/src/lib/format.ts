export function formatBytes(bytes: number): string {
  if (!Number.isFinite(bytes) || bytes <= 0) return '0 B';
  if (bytes < 1024) return `${bytes} B`;
  if (bytes < 1024 * 1024) return `${(bytes / 1024).toFixed(1)} KB`;
  return `${(bytes / (1024 * 1024)).toFixed(2)} MB`;
}

export function formatUptime(sec: number): string {
  const s = Math.max(0, Math.floor(sec));
  const d = Math.floor(s / 86400);
  const h = Math.floor((s % 86400) / 3600);
  const m = Math.floor((s % 3600) / 60);
  if (d > 0) return `${d} T ${h} Std`;
  if (h > 0) return `${h} Std ${m} Min`;
  return `${m} Min ${s % 60} Sek`;
}

export function formatTemp(value: number | undefined | null, target?: number): string {
  if (value === undefined || value === null || !Number.isFinite(value)) return '—';
  const cur = `${Math.round(value)}°`;
  return target && target > 0 ? `${cur} / ${Math.round(target)}°` : cur;
}

export function formatEta(minutes: number): string {
  const m = Math.max(0, Math.round(minutes));
  if (m < 1) return 'unter 1 Min';
  if (m < 60) return `${m} Min`;
  const h = Math.floor(m / 60);
  const rest = m % 60;
  return rest === 0 ? `${h} Std` : `${h} Std ${rest} Min`;
}

export function stateLabelDe(state: string): string {
  switch ((state || '').toUpperCase()) {
    case 'IDLE':
      return 'Bereit';
    case 'PREPARE':
      return 'Vorbereitung';
    case 'RUNNING':
      return 'Druckt';
    case 'PAUSE':
      return 'Pausiert';
    case 'FINISH':
      return 'Fertig';
    case 'FAILED':
      return 'Fehlgeschlagen';
    default:
      return state || 'Unbekannt';
  }
}

export function stateTone(state: string): 'success' | 'warning' | 'danger' | 'accent' | 'muted' {
  switch ((state || '').toUpperCase()) {
    case 'RUNNING':
      return 'success';
    case 'PAUSE':
      return 'warning';
    case 'FINISH':
      return 'accent';
    case 'FAILED':
      return 'danger';
    case 'PREPARE':
      return 'accent';
    case 'IDLE':
      return 'muted';
    default:
      return 'muted';
  }
}

export function signalLevel(rssi: number): number {
  return rssi >= -55 ? 4 : rssi >= -67 ? 3 : rssi >= -78 ? 2 : rssi >= -90 ? 1 : 0;
}

export function progressTone(state: string): 'success' | 'warning' | 'danger' | 'accent' {
  switch ((state || '').toUpperCase()) {
    case 'PAUSE':
      return 'warning';
    case 'FAILED':
      return 'danger';
    case 'FINISH':
      return 'accent';
    default:
      return 'success';
  }
}
