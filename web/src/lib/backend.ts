import type {
  ConfigResponse,
  DeviceInfo,
  GithubUpdateResponse,
  PrinterUpdate,
  ReleaseInfo,
  StatusResponse,
  WifiUpdate,
} from './types';

export interface Backend {
  kind: 'live' | 'remote' | 'demo';
  baseUrl: string;
  getStatus(): Promise<StatusResponse>;
  getConfig(): Promise<ConfigResponse>;
  updateWifi(update: WifiUpdate): Promise<{ config: ConfigResponse; rebootRequired: boolean }>;
  updatePrinters(update: PrinterUpdate): Promise<{ config: ConfigResponse; rebootRequired: boolean }>;
  checkRelease(): Promise<ReleaseInfo>;
  updateFromGithub(): Promise<GithubUpdateResponse>;
  uploadFirmware(file: File, onProgress?: (pct: number) => void): Promise<{ size?: number }>;
  reboot(): Promise<void>;
  factoryReset(): Promise<void>;
}

export class ApiError extends Error {
  status: number;
  constructor(message: string, status = 0) {
    super(message);
    this.status = status;
  }
}

async function httpJson<T>(base: string, path: string, init: RequestInit = {}, timeoutMs = 9000): Promise<T> {
  const ctrl = new AbortController();
  const timer = window.setTimeout(() => ctrl.abort(), timeoutMs);
  const headers: Record<string, string> = { ...(init.headers as Record<string, string> | undefined) };
  if (typeof init.body === 'string' && !headers['Content-Type']) headers['Content-Type'] = 'application/json';
  try {
    const res = await fetch(base + path, { ...init, headers, signal: ctrl.signal, cache: 'no-store' });
    const text = await res.text();
    let data: unknown = null;
    try {
      data = text ? JSON.parse(text) : null;
    } catch {
      /* not json */
    }
    if (!res.ok) {
      const msg = (data as { error?: string } | null)?.error || `${res.status} ${res.statusText}`;
      throw new ApiError(msg, res.status);
    }
    return data as T;
  } catch (err) {
    if (err instanceof ApiError) throw err;
    if ((err as Error).name === 'AbortError') throw new ApiError('Zeitüberschreitung – Gerät antwortet nicht.');
    throw new ApiError((err as Error).message || 'Netzwerkfehler');
  } finally {
    window.clearTimeout(timer);
  }
}

export async function probeDevice(base: string, timeoutMs = 1500): Promise<DeviceInfo | null> {
  try {
    return await httpJson<DeviceInfo>(base, '/api/meta', {}, timeoutMs);
  } catch {
    return null;
  }
}

export class HttpBackend implements Backend {
  kind: 'live' | 'remote';
  baseUrl: string;

  constructor(baseUrl: string, kind: 'live' | 'remote') {
    this.baseUrl = baseUrl.replace(/\/+$/, '');
    this.kind = kind;
  }

  getStatus() {
    return httpJson<StatusResponse>(this.baseUrl, '/api/status', {}, 4000);
  }
  getConfig() {
    return httpJson<ConfigResponse>(this.baseUrl, '/api/config');
  }
  updateWifi(update: WifiUpdate) {
    return httpJson<{ config: ConfigResponse; rebootRequired: boolean }>(this.baseUrl, '/api/config/wifi', {
      method: 'PUT',
      body: JSON.stringify(update),
    });
  }
  updatePrinters(update: PrinterUpdate) {
    return httpJson<{ config: ConfigResponse; rebootRequired: boolean }>(this.baseUrl, '/api/config/printers', {
      method: 'PUT',
      body: JSON.stringify(update),
    });
  }
  checkRelease() {
    return httpJson<ReleaseInfo>(this.baseUrl, '/api/release', {}, 20000);
  }
  updateFromGithub() {
    return httpJson<GithubUpdateResponse>(this.baseUrl, '/api/update/github', { method: 'POST' }, 180000);
  }
  uploadFirmware(file: File, onProgress?: (pct: number) => void): Promise<{ size?: number }> {
    return new Promise((resolve, reject) => {
      const xhr = new XMLHttpRequest();
      xhr.open('POST', `${this.baseUrl}/api/update/upload`);
      xhr.timeout = 180000;
      xhr.upload.onprogress = (e) => {
        if (e.lengthComputable && onProgress) onProgress(Math.round((e.loaded / e.total) * 100));
      };
      xhr.onload = () => {
        let data: { ok?: boolean; size?: number; error?: string } | null = null;
        try {
          data = xhr.responseText ? JSON.parse(xhr.responseText) : null;
        } catch {
          /* not json */
        }
        if (xhr.status >= 200 && xhr.status < 300 && data && data.ok !== false) {
          resolve({ size: data.size });
        } else {
          reject(new ApiError(data?.error || `${xhr.status} ${xhr.statusText}`, xhr.status));
        }
      };
      xhr.onerror = () => reject(new ApiError('Netzwerkfehler beim Firmware-Upload.'));
      xhr.ontimeout = () => reject(new ApiError('Zeitüberschreitung beim Firmware-Upload.'));
      const fd = new FormData();
      fd.append('firmware', file, file.name);
      xhr.send(fd);
    });
  }
  async reboot() {
    await httpJson(this.baseUrl, '/api/system/reboot', { method: 'POST' }, 4000);
  }
  async factoryReset() {
    await httpJson(this.baseUrl, '/api/system/reset', { method: 'POST', body: JSON.stringify({ confirm: 'RESET' }) }, 8000);
  }
}
