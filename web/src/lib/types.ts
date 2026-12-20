export interface DeviceInfo {
  name: string;
  version: string;
  build: string;
  chip: string;
  mac: string;
  uptimeSec: number;
  heapFree: number;
  heapTotal: number;
  psramFree: number;
  psramTotal: number;
  flashUsed: number;
  flashTotal: number;
  webBuild: string;
}

export interface NetworkInfo {
  mode: 'sta' | 'ap' | 'offline';
  staConnected: boolean;
  ssid: string;
  ip: string;
  rssi: number;
  hostname: string;
  apActive: boolean;
  apSsid: string;
  apIp: string;
  stationConfigured: boolean;
}

export interface OtaInfo {
  active: boolean;
  error: string;
}

export interface PrinterLive {
  idx: number;
  name: string;
  state: string;
  job_name: string;
  progress: number;
  remaining_min: number;
  temp_nozzle: number;
  temp_nozzle_t: number;
  temp_bed: number;
  temp_bed_t: number;
  temp_chamber: number;
  layer_cur: number;
  layer_total: number;
  plate_num: number;
  speed_pct: number;
  wifi_signal: number;
  sd_present: boolean;
  has_thumb: boolean;
  thumb_gen: number;
  has_camera: boolean;
  camera_gen: number;
}

export interface StatusResponse {
  meta: DeviceInfo;
  network: NetworkInfo;
  printers: PrinterLive[];
  ota: OtaInfo;
}

export interface PrinterPublicConfig {
  ip: string;
  serial: string;
  accessCodeSet: boolean;
  previewIp?: string;
}

export interface WifiConfig {
  ssid: string;
  passSet: boolean;
  hostname: string;
}

export interface ConfigResponse {
  wifi: WifiConfig;
  printerCount: number;
  printers: PrinterPublicConfig[];
}

export interface PrinterUpdate {
  count: number;
  printers: { ip: string; serial: string; accessCode?: string; previewIp?: string }[];
}

export interface WifiUpdate {
  ssid: string;
  pass?: string;
}

export interface ReleaseInfo {
  tag: string;
  update: boolean;
}

export interface GithubUpdateResponse {
  ok: boolean;
  tag?: string;
}

export const MAX_PRINTERS = 4;
