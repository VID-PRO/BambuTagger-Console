# <img alt="logo" src="Logo/bambutagger.png" height="36" />  BambuTagger-Console

Multi-printer touchscreen dashboard for Bambu Lab printers. Runs on the Sunton ESP32-8048S043 (ESP32-S3, 800×480 RGB display) with real-time MQTT status, print thumbnails, and a modern embedded web UI for configuration and live monitoring.

[![ko-fi](https://ko-fi.com/img/githubbutton_sm.svg)](https://ko-fi.com/G8M220JASY)

<p align="center">
<img alt="BambuTagger" src="Pics/main.jpg" width="400">
</p>

---

## Screenshots

| Live overview & printer cards | Printer configuration |
| --- | --- |
| [![Console web UI overview with live printer cards, progress, temperatures and status rail](docs/screenshots/overview.png)](docs/screenshots/overview.png) | [![Printer configuration for up to four printers with IP, serial number and access code](docs/screenshots/printer.png)](docs/screenshots/printer.png) |
| **Network & hotspot** | **Setup guide** |
| [![Network settings with WiFi status, RSSI, hostname, hotspot info and credentials](docs/screenshots/network.png)](docs/screenshots/network.png) | [![Step-by-step setup guide for WiFi, printers and firmware updates](docs/screenshots/guide.png)](docs/screenshots/guide.png) |
| **Firmware, OTA & diagnostics** | |
| [![Firmware page with device info, memory usage, GitHub release check and OTA install](docs/screenshots/firmware.png)](docs/screenshots/firmware.png) | |

Screenshots are taken from the built-in demo mode (`?demo=1`) of the embedded web UI.

---

## Features

| Category | Details |
|----------|---------|
| **Multi-printer** | Up to 4 printers on one screen; grid overview + full-screen detail per printer |
| **Live MQTT** | Connects directly to each printer on LAN (no cloud); nozzle / bed / chamber temps, progress, layers, remaining time, speed |
| **Thumbnails** | Downloads print thumbnail via FTPS and displays it on both grid cards and detail views |
| **Web UI** | Modern German UI (Overview, Printers, Network, Guide, Firmware) embedded as gzip assets; live printer cards, WiFi + up to 4 printers, demo mode, responsive |
| **OTA updates** | One-click firmware update from GitHub Releases via web UI or touchscreen with on-screen progress |
| **Persistent config** | All settings stored in ESP32 NVS, survives reboots, backward-compatible migration from single-printer format |
| **Dark UI** | Clean dark theme with green Bambu-style accents, sidebar navigation, capacitive touch |

---

## Hardware

### Bill of Materials

| Component | Notes | Buy |
|-----------|-------|-----|
| **Sunton ESP32-8048S043** | ESP32-S3, 800×480 RGB, GT911 touch | https://www.aliexpress.com/item/1005006032801470.html |

### Specifications

| Component | Details |
|-----------|---------|
| MCU | ESP32-S3 (240 MHz, dual-core) |
| Display | 800 × 480 RGB (16-bit), ~60 fps |
| Touch | GT911 (capacitive, I²C) |
| PSRAM | 8 MB OPI (used for frame buffers + thumbnail decode) |
| Flash | 16 MB |

---

## Software

### Required Libraries (PlatformIO)

| Library | Version | Purpose |
|---------|---------|---------|
| `LovyanGFX` | ^1.1.16 | Display driver + image decode |
| `LVGL` | ^8.3.11 | UI framework |
| `PubSubClient` | ^2.8 | MQTT client |
| `ArduinoJson` | ^7.0.4 | JSON parsing |
| `mbedTLS` | Built-in | TLS for MQTT + FTPS |

### Building

```bash
# Install PlatformIO (if not already)
pip install platformio

# Build
pio run -e esp32-8048s043

# Flash
pio run -e esp32-8048s043 -t upload

# Monitor
pio device monitor -b 115200
```

#### Rebuilding the embedded web UI

The built web assets (`src/ui/web_assets.cpp` / `.h`) are committed, so PlatformIO and the GitHub workflow build the firmware without Node.js. Only rebuild them after changing files under `web/`:

```bash
cd web
npm install
npm run build
cd ..
python scripts/embed_web.py
```

`web/node_modules/` and `web/dist/` are ignored by git. The script embeds all files from `web/dist` as gzip-compressed assets and updates `WEB_BUILD_ID`.

### Board Settings (platformio.ini)

| Setting | Value |
|---------|-------|
| Board | `esp32-s3-devkitc-1` |
| Flash Size | 16 MB |
| PSRAM | OPI (Octal) |
| Partition Scheme | `huge_app_ota.csv` (16 MB flash, 2 × 2 MB OTA slots) |

---

## Web Interface

Open a browser at `http://bambutagger-console.local` (mDNS) or the device IP shown in the sidebar / serial log. In setup mode without saved WiFi credentials the Console opens the open hotspot **BambuTagger-Console** and serves the same web UI at `http://192.168.4.1`.

The UI is in German and adapts to desktop and mobile:

| Page | Description |
|------|-------------|
| **Übersicht** | Live dashboard with console status, WLAN, stats and one printer card per configured printer (progress, remaining time, temperatures, layer, speed, thumbnail) |
| **Drucker** | Configure 1–4 printers: IP/hostname, serial number and access code. Codes are stored on the device only and never returned in plain text |
| **Netzwerk** | Current WLAN/hotspot status and changing the 2.4 GHz WiFi credentials (save & reboot) |
| **Anleitung** | Step-by-step setup, connection data and troubleshooting |
| **Firmware** | System info, memory usage, GitHub release check, one-click OTA update, reboot and factory reset |

### Demo mode & remote connection

- Open `http://<device>/…?demo=1` (or open the built `index.html` without a device) to run the UI with simulated printers and settings.
- In demo mode, **Mit Gerät verbinden** connects the browser to a real Console in the same network (the firmware enables CORS on `/api/*`, including `OPTIONS` preflight).
- The sticky **Console-Status** rail shows connection path, WLAN/hotspot, configured printers, per-printer state, address, hostname, firmware and uptime.

### HTTP API

| Method | Endpoint | Description |
|--------|----------|-------------|
| `GET` | `/api/meta` | Device metadata (probe for live/demo detection, also used by remote connect) |
| `GET` | `/api/status` | `meta`, `network`, live `printers[]` (same data as display) and `ota` state |
| `GET` | `/api/config` | Saved WiFi (SSID, `passSet`, hostname), printer count and printer entries (`accessCodeSet`) |
| `PUT` | `/api/config/wifi` | Save SSID and optional password (`{"ssid":"…","pass":"…"}`) → `{rebootRequired, config}` |
| `PUT` | `/api/config/printers` | Save 1–4 printers (`{"count":N,"printers":[{ip,serial,accessCode?}]}`) → `{rebootRequired, config}` |
| `GET` | `/api/thumb?idx=0&t=GEN` | Current print thumbnail PNG (from PSRAM) |
| `GET` | `/api/release` | Check latest GitHub release (`{"tag":"v…","update":true|false}`) |
| `POST` | `/api/update/github` | Download and flash latest GitHub release, then reboot |
| `POST` | `/api/system/reboot` | Reboot the Console |
| `POST` | `/api/system/reset` | Factory reset (`{"confirm":"RESET"}`): clears NVS, boots into hotspot mode |

All JSON API responses include `Cache-Control: no-store` and CORS headers. Static assets are embedded gzip files served with `Content-Encoding: gzip`; the index is served with `Cache-Control: no-cache`. Saving WiFi/printer settings stores values in NVS and reboots automatically shortly after the response, so the browser can show the confirmation first. The firmware reads from `bambutagger-console` as hostname.

Legacy paths (`/config/wifi`, `/config/printers`, `/update`, `/save`) redirect to the matching hash route (`/#/network`, `/#/printer`, `/#/firmware`). Unknown paths on the captive hotspot redirect to `http://192.168.4.1/`.

---

## UI Layout

### Overview (2+ printers)

```
┌──────────────────────────────────────────────────────┐
│ ┌──────────────────┐ ┌──────────────────┐            │
│ │ Printer 1        │ │ Printer 2        │            │
│ │ [THUMB] JOB NAME │ │ [THUMB] JOB NAME │            │
│ │        220°C     │ │        215°C     │            │
│ │         55°C     │ │         50°C     │            │
│ │         32°C     │ │         30°C     │            │
│ │ ████████░░ 72%   │ │ ██████░░░░ 55%   │            │
│ │         🔄 1h20m │ │        🔄 0h45m │            │
│ └──────────────────┘ └──────────────────┘            │
├──────────────────────────────────────────────────────┤
│ [B] [📋] [⚙] [WiFi]              STATUS:  RUNNING   │
└──────────────────────────────────────────────────────┘
```

### Detail (single printer / tap card)

```
┌─────────────────────────────────────────────────────────┐
│ [BACK]  Printer 1                      [RUNNING]        │
│ ┌────────┐   🌡 Nozzle   220°C / 220°C                  │
│ │        │   🏠 Bed       55°C /  55°C                 │
│ │ THUMB  │   🔄 Chamber   32°C                         │
│ │        │                                         v    │
│ └────────┘   📋 Layers   72 / 100                      │
│              🔄 Remaining  0h 43m                      │
│              ▶ Speed     100%                          │
│ ████████████████░░░░░░░░░░░░░░░░░░  72%                 │
└─────────────────────────────────────────────────────────┘
```

---

## Printer Connection

| Parameter | Value |
|-----------|-------|
| Protocol | MQTT over TLS |
| Port | 8883 |
| Username | `bblp` (fixed) |
| Password | Printer Access Code |
| Subscribe | `device/<SERIAL>/report` |
| Publish | `device/<SERIAL>/request` |
| Thumbnail | FTPS (implicit TLS, port 990) at `/cache/` |

> TLS certificate verification is skipped — Bambu uses a self-signed certificate. All communication stays on your local network.

---

## Configuration Defaults

| Setting | Default |
|---------|---------|
| WiFi SSID | (empty, uses `DEFAULT_WIFI_SSID` in config.h) |
| WiFi Password | (empty, uses `DEFAULT_WIFI_PASSWORD` in config.h) |
| Printer IP | 192.168.1.100 |
| Printer Serial | (empty, uses `DEFAULT_BAMBU_SERIAL` in config.h) |
| Access Code | (empty, uses `DEFAULT_BAMBU_CODE` in config.h) |
| Max Printers | 4 |
| Hostname | `bambutagger-console` (mDNS: `http://bambutagger-console.local`) |
| Setup Hotspot | `BambuTagger-Console` (open, no password, `http://192.168.4.1`) |
| MQTT TLS | Yes (port 8883, no cert verify) |

---

## OTA Updates

- **Trigger**: Firmware page in the web UI (or Einstellungen → Firmware-Upgrade on the touchscreen) checks GitHub Releases and installs the latest `BambuTagger-Console.ino.bin`
- **Overlay**: Full-screen progress with status text and progress bar during download/flash
- **Endpoint**: `POST /api/update/github` (web UI) or `ota_update.cpp` task (touchscreen)
- **Artifact**: GitHub release asset `BambuTagger-Console.ino.bin` written to the inactive OTA partition
- Device auto-reboots after successful flash; WiFi and printer settings in NVS remain intact
- Saving WiFi/printer settings via `PUT /api/config/*` also reboots the Console shortly after the response is sent

---

## Project Structure

```
BambuTagger-Console/
├── platformio.ini                # Build config
├── include/
│   └── lv_conf.h                 # LVGL 8.3 configuration
├── scripts/
│   └── embed_web.py              # Embeds web/dist as gzip assets → src/ui/web_assets.*
├── web/                          # React + Vite web UI sources
│   ├── src/                      # App shell, pages, store/backends, demo mock, styles
│   └── dist/                     # Build output (ignored by git)
└── src/
    ├── config.h                  # Default credentials + constants + hostname
    ├── main.cpp                  # Entry point, FreeRTOS tasks (Core 0/1)
    ├── wifi_portal.h             # HTTP server + JSON API + asset serving + AP portal
    ├── display/
    │   └── display_driver.h      # LovyanGFX + LVGL bridge
    ├── bambu/
    │   ├── bambu_client.h/.cpp   # MQTT status client
    │   ├── ftps_client.h/.cpp    # Thumbnail downloader (FTPS)
    │   └── bambu_tls_client.h/.cpp  # Low-level TLS helper
    └── ui/
        ├── ui_manager.h/.cpp     # Sidebar + screen switcher
        ├── web_dashboard.h       # Shared WebPrinterStatus struct/globals
        ├── web_assets.h/.cpp     # Generated embedded gzip assets + webAssetFind()
        ├── screen_overview.h/.cpp    # Printer grid overview
        ├── screen_status.h/.cpp      # Printer detail screen
        ├── screen_config_wifi.h/.cpp # WiFi config
        └── screen_config_printer.h/.cpp  # Printer config
```

---

## Troubleshooting

| Symptom | Fix |
|---------|-----|
| Display stays black | Check backlight pin (GPIO 2) and PSRAM allocation |
| Touch not responding | GT911 I²C address may be `0x14` instead of `0x5D` — change in `display_driver.h` |
| MQTT won't connect | Verify printer IP, serial, and access code; ensure printer is on same LAN |
| Thumbnail missing | Some firmware versions serve different paths; check serial monitor logs |
| PSRAM alloc fails | Ensure `board_build.psram_type = opi` and `board_build.arduino.memory_type = qio_opi` in platformio.ini |

---

## Credits & References

- [Bambu-Research-Group/RFID-Tag-Guide](https://github.com/Bambu-Research-Group/RFID-Tag-Guide)
- Display library: [LovyanGFX](https://github.com/lovyan03/LovyanGFX)
- UI framework: [LVGL](https://lvgl.io/)
- MQTT client: [PubSubClient](https://github.com/knolleary/pubsubclient)

---

## License

MIT — free to use, modify, and share.
