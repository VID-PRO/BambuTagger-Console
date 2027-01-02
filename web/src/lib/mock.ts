import type { Backend } from './backend';
import { ApiError } from './backend';
import type {
  ConfigResponse,
  GithubUpdateResponse,
  PrinterLive,
  PrinterUpdate,
  ReleaseInfo,
  StatusResponse,
  WifiUpdate,
} from './types';
import { MAX_PRINTERS } from './types';

const sleep = (ms: number) => new Promise<void>((r) => window.setTimeout(r, ms));

function emptyPrinter() {
  return { ip: '', serial: '', accessCodeSet: false, previewIp: '' };
}

function cloneConfig(cfg: ConfigResponse): ConfigResponse {
  return {
    wifi: { ...cfg.wifi },
    printerCount: cfg.printerCount,
    printers: cfg.printers.map((p) => ({ ...p })),
  };
}

const DEFAULT_CONFIG: ConfigResponse = {
  wifi: { ssid: 'Demo-WLAN', passSet: true, hostname: 'bambutagger-viewbuddy' },
  printerCount: 2,
  printers: [
    { ip: '192.168.1.50', serial: '01P00A123456789', accessCodeSet: true, previewIp: '' },
    { ip: '192.168.1.51', serial: '01P00A987654321', accessCodeSet: true, previewIp: '' },
    emptyPrinter(),
    emptyPrinter(),
  ],
};

export class MockBackend implements Backend {
  kind = 'demo' as const;
  baseUrl = '';
  private config: ConfigResponse = cloneConfig(DEFAULT_CONFIG);
  private startedAt = Date.now();
  private version = '1.3.2';
  private releaseTag = 'v1.4.0';

  static async create(): Promise<MockBackend> {
    return new MockBackend();
  }

  private releaseAvailable(): boolean {
    return this.releaseTag.replace(/^v/, '') !== this.version;
  }

  private printerName(idx: number, serial: string): string {
    const tag = serial.slice(-3);
    return tag ? `3DP-01P-${tag}` : `Drucker ${idx + 1}`;
  }

  async getStatus(): Promise<StatusResponse> {
    await sleep(20);
    const uptimeSec = Math.floor((Date.now() - this.startedAt) / 1000) + 2740;
    const staUp = this.config.wifi.ssid.length > 0;
    const apActive = !staUp;
    const elapsed = Math.max(0, (Date.now() - this.startedAt) / 1000);

    const totalSec = 2520;
    const baseSec = 900 + elapsed;
    const progress = Math.min(100, Math.floor((baseSec / totalSec) * 100));
    const remainingMin = Math.max(0, Math.ceil((totalSec - baseSec) / 60));
    const printingFinished = progress >= 100;

    const printers: PrinterLive[] = [];
    for (let i = 0; i < this.config.printerCount; i++) {
      const cfg = this.config.printers[i] ?? emptyPrinter();
      const serial = cfg.serial.trim();
      const name = this.printerName(i, serial);
      const running = i === 0 && staUp && Boolean(serial) && !printingFinished;
      const finished = i === 0 && staUp && Boolean(serial) && printingFinished;
      const state = running ? 'RUNNING' : finished ? 'FINISH' : 'IDLE';

      let layerCur = 0;
      let layerTotal = 0;
      let jobName = '';
      if (running || finished) {
        jobName = 'Benchy_Hull_0.2mm.3mf';
        layerTotal = 187;
        layerCur = Math.max(1, Math.min(layerTotal, Math.round((progress / 100) * layerTotal)));
      }

      const nozzleTemp = running || finished ? 219.4 + Math.sin(elapsed / 7) * 0.9 : 28.2;
      const nozzleTarget = running || finished ? 220 : 0;
      const bedTemp = running || finished ? 60.1 + Math.sin(elapsed / 11) * 0.4 : 25.4;
      const bedTarget = running || finished ? 60 : 0;
      const chamberTemp = running || finished ? 35.2 + Math.sin(elapsed / 13) * 0.5 : 24.1;

      let wifi = -58 - (i % 3) * 4;
      if (i === 1) wifi = -64;
      if (i === 2) wifi = -53;
      if (!serial) wifi = 0;

      printers.push({
        idx: i,
        name,
        state,
        job_name: jobName,
        progress: running || finished ? progress : 0,
        remaining_min: running ? remainingMin : 0,
        temp_nozzle: nozzleTemp,
        temp_nozzle_t: nozzleTarget,
        temp_bed: bedTemp,
        temp_bed_t: bedTarget,
        temp_chamber: chamberTemp,
        layer_cur: layerCur,
        layer_total: layerTotal,
        plate_num: 1,
        speed_pct: 100,
        wifi_signal: wifi,
        sd_present: Boolean(serial),
        has_thumb: false,
        thumb_gen: 0,
        has_camera: false,
        camera_gen: 0,
      });
    }

    const heapTotal = 327680;
    const heapFree = Math.max(92000, 168320 - ((uptimeSec % 60) * 180));
    return {
      meta: {
        name: 'BambuTagger-ViewBuddy',
        version: this.version,
        build: 'Demo-Simulation',
        chip: 'ESP32-S3 rev 0 (Demo)',
        mac: 'E0:72:A1:E6:AA:4C',
        uptimeSec,
        heapFree,
        heapTotal,
        psramFree: 6291456,
        psramTotal: 8388608,
        flashUsed: 1872000,
        flashTotal: 2097152,
        webBuild: 'demo',
      },
      network: {
        mode: staUp ? 'sta' : 'ap',
        staConnected: staUp,
        ssid: staUp ? this.config.wifi.ssid : '',
        ip: staUp ? '192.168.1.92' : '',
        rssi: staUp ? -56 : 0,
        hostname: this.config.wifi.hostname,
        apActive,
        apSsid: 'BambuTagger-ViewBuddy',
        apIp: apActive ? '192.168.4.1' : '',
        stationConfigured: this.config.wifi.ssid.length > 0,
      },
      printers,
      ota: { active: false, error: '' },
    };
  }

  async getConfig(): Promise<ConfigResponse> {
    await sleep(20);
    return cloneConfig(this.config);
  }

  async updateWifi(update: WifiUpdate) {
    await sleep(250);
    const ssid = update.ssid.trim();
    this.config.wifi.ssid = ssid;
    if (update.pass !== undefined && update.pass.length > 0) this.config.wifi.passSet = true;
    return { config: cloneConfig(this.config), rebootRequired: true };
  }

  async updatePrinters(update: PrinterUpdate) {
    await sleep(250);
    const count = Math.max(1, Math.min(MAX_PRINTERS, Math.round(update.count)));
    this.config.printerCount = count;
    for (let i = 0; i < count; i++) {
      const inc = update.printers[i] ?? { ip: '', serial: '' };
      const prev = this.config.printers[i] ?? emptyPrinter();
      this.config.printers[i] = {
        ip: inc.ip.trim(),
        serial: inc.serial.trim(),
        accessCodeSet: prev.accessCodeSet || Boolean(inc.accessCode && inc.accessCode.trim()),
        previewIp: (inc.previewIp ?? prev.previewIp ?? '').trim(),
      };
    }
    while (this.config.printers.length < MAX_PRINTERS) this.config.printers.push(emptyPrinter());
    return { config: cloneConfig(this.config), rebootRequired: true };
  }

  async checkRelease(): Promise<ReleaseInfo> {
    await sleep(600);
    return { tag: this.releaseTag, update: this.releaseAvailable() };
  }

  async updateFromGithub(): Promise<GithubUpdateResponse> {
    await sleep(1200);
    if (!this.releaseAvailable()) throw new ApiError(`Bereits aktuell (v${this.version}).`);
    this.version = this.releaseTag.replace(/^v/, '');
    return { ok: true, tag: `v${this.version}` };
  }

  async uploadFirmware(file: File, onProgress?: (pct: number) => void): Promise<{ size?: number }> {
    const steps = 10;
    for (let i = 1; i <= steps; i++) {
      await sleep(90);
      onProgress?.(Math.round((i / steps) * 100));
    }
    return { size: file.size };
  }

  async reboot(): Promise<void> {
    await sleep(200);
    this.startedAt = Date.now();
  }

  async factoryReset(): Promise<void> {
    await sleep(250);
    this.config = {
      wifi: { ssid: '', passSet: false, hostname: 'bambutagger-viewbuddy' },
      printerCount: 1,
      printers: [emptyPrinter(), emptyPrinter(), emptyPrinter(), emptyPrinter()],
    };
  }
}
