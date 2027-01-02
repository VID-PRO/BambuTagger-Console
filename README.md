<p align="center">
  <img src="Logo/klein.png" alt="BambuTagger" width="220">
</p>

<h1 align="center">BambuTagger-ViewBuddy</h1>

<p align="center">
  <strong>Multi-printer touchscreen dashboard for Bambu Lab printers</strong><br>
  ESP32-8048S043 · 800×480 display · live MQTT status · embedded React/Vite web UI
</p>

<p align="center">
  <a href="https://www.bambutagger.de"><img alt="BambuTagger" src="https://img.shields.io/badge/BambuTagger-Project-00C64D?style=flat-square"></a>
  <img alt="Platform" src="https://img.shields.io/badge/Platform-ESP32--S3-2D2D2D?style=flat-square">
  <img alt="Framework" src="https://img.shields.io/badge/Framework-Arduino-2D2D2D?style=flat-square">
  <img alt="Web UI" src="https://img.shields.io/badge/Web_UI-React_%2B_Vite-61DAFB?style=flat-square">
  <a href="LICENSE"><img alt="License" src="https://img.shields.io/badge/License-AGPL--3.0-blue?style=flat-square"></a>
  <a href="https://ko-fi.com/bambutagger"><img alt="Ko-fi" src="https://img.shields.io/badge/Ko--fi-Support-FF5E5B?style=flat-square&logo=ko-fi&logoColor=white"></a>
</p>

<p align="center">
  <a href="docs/screenshots/overview.png"><img src="docs/screenshots/overview.png" alt="BambuTagger-ViewBuddy web UI overview with live printer cards, progress, temperatures and status rail" width="760"></a><br>
  <sub><b>Web UI · Overview</b> — live printer cards with progress, temperatures and status rail (demo mode).</sub>
</p>

**English** | [Deutsch](README-de.md)

> [!NOTE]
> Independent community project — not affiliated with or endorsed by Bambu Lab. Printer communication stays on your local network.

---

## Screenshots

<table>
  <tr>
    <td align="center" width="50%">
      <a href="docs/screenshots/printer.png"><img src="docs/screenshots/printer.png" alt="Printer configuration for up to four printers with IP, serial number and access code" width="380"></a><br>
      <sub><b>Printer configuration</b> — up to four printers with IP/hostname, serial number and access code</sub>
    </td>
    <td align="center" width="50%">
      <a href="docs/screenshots/network.png"><img src="docs/screenshots/network.png" alt="Network settings with WiFi status, RSSI, hostname, hotspot info and credentials" width="380"></a><br>
      <sub><b>Network &amp; hotspot</b> — WiFi status, signal, hostname, hotspot info and credentials</sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%">
      <a href="docs/screenshots/guide.png"><img src="docs/screenshots/guide.png" alt="Step-by-step setup guide for WiFi, printers and firmware updates" width="380"></a><br>
      <sub><b>Setup guide</b> — WiFi, printer and firmware setup with troubleshooting</sub>
    </td>
    <td align="center" width="50%">
      <a href="docs/screenshots/firmware.png"><img src="docs/screenshots/firmware.png" alt="Firmware page with device info, memory usage, GitHub release check and OTA install" width="380"></a><br>
      <sub><b>Firmware, OTA &amp; diagnostics</b> — device info, memory, GitHub release check, OTA install, reboot and reset</sub>
    </td>
  </tr>
</table>

Screenshots are taken from the built-in demo mode (`?demo=1`) of the embedded web UI.

---

## Features

| Category | Details |
|----------|---------|
| **Multi-printer** | Up to 4 printers on one screen; grid overview + full-screen detail per printer |
| **Live MQTT** | Connects directly to each printer on LAN (no cloud); nozzle / bed / chamber temps, progress, layers, remaining time, speed |
| **Thumbnail & Kamera** | Downloads print thumbnail via FTPS and displays it on grid cards, detail views and the web dashboard; while printing/paused/finished it alternates every 5 s with a live chamber-camera still (TLS port 6000, `mem:/26`, same as Knomi) and falls back to the thumbnail permanently when the camera is unavailable |
| **Web UI** | Modern German UI (Overview, Printers, Network, Guide, Firmware) embedded as gzip assets; live printer cards, WiFi + up to 4 printers, demo mode, responsive |
| **OTA updates** | One-click firmware update from GitHub Releases via web UI or touchscreen with on-screen progress |
| **Persistent config** | All settings stored in ESP32 NVS, survives reboots, backward-compatible migration from single-printer format |
| **Display UI** | SpoolBuddy-style dark interface with header bar, status strip and bottom navigation (Status / Printer / WiFi); capacitive touch |

---

## Hardware

<p align="center">
  <img src="Pics/main.jpg" alt="BambuTagger-ViewBuddy 800x480 display UI showing the Status screen for an active print" width="420"><br>
  <sub>BambuTagger-ViewBuddy display UI on the Sunton ESP32-8048S043 (800×480 touch display) — Status screen</sub>
</p>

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

Open a browser at `http://bambutagger-viewbuddy.local` (mDNS) or the device IP shown in the sidebar / serial log. In setup mode without saved WiFi credentials the ViewBuddy opens the WPA2 hotspot **BambuTagger-ViewBuddy** (password `987654321`) and serves the same web UI at `http://192.168.4.1`.

The UI is in German and adapts to desktop and mobile:

| Page | Description |
|------|-------------|
| **Übersicht** | Live dashboard with ViewBuddy status, WLAN, stats and one printer card per configured printer (progress, remaining time, temperatures, layer, speed, preview box alternating every 5 s between thumbnail and camera still) |
| **Drucker** | Configure 1–4 printers: IP/hostname, serial number, access code and an optional **preview/camera IP** (direct printer address for FTPS thumbnail + camera port 6000 when the ViewBuddy reaches MQTT through a proxy/gateway). Codes are stored on the device only and never returned in plain text |
| **Netzwerk** | Current WLAN/hotspot status and changing the 2.4 GHz WiFi credentials (save & reboot) |
| **Anleitung** | Step-by-step setup, connection data and troubleshooting |
| **Firmware** | System info, memory usage, GitHub release check, one-click OTA update, reboot and factory reset |

### Demo mode & remote connection

- Open `http://<device>/…?demo=1` (or open the built `index.html` without a device) to run the UI with simulated printers and settings.
- In demo mode, **Mit Gerät verbinden** connects the browser to a real ViewBuddy in the same network (the firmware enables CORS on `/api/*`, including `OPTIONS` preflight).
- The sticky **ViewBuddy-Status** rail shows connection path, WLAN/hotspot, configured printers, per-printer state, address, hostname, firmware and uptime.

### HTTP API

| Method | Endpoint | Description |
|--------|----------|-------------|
| `GET` | `/api/meta` | Device metadata (probe for live/demo detection, also used by remote connect) |
| `GET` | `/api/status` | `meta`, `network`, live `printers[]` (same data as display) and `ota` state |
| `GET` | `/api/config` | Saved WiFi (SSID, `passSet`, hostname), printer count and printer entries (`accessCodeSet`) |
| `PUT` | `/api/config/wifi` | Save SSID and optional password (`{"ssid":"…","pass":"…"}`) → `{rebootRequired, config}` |
| `PUT` | `/api/config/printers` | Save 1–4 printers (`{"count":N,"printers":[{ip,serial,accessCode?,previewIp?}]}`) → `{rebootRequired, config}` |
| `GET` | `/api/thumb?idx=0&t=GEN` | Current print thumbnail PNG (from PSRAM) |
| `GET` | `/api/camera?idx=0&t=GEN` | Latest chamber-camera JPEG still (from PSRAM, updated while printing/paused) |
| `GET` | `/api/release` | Check latest GitHub release (`{"tag":"v…","update":true|false}`) |
| `POST` | `/api/update/github` | Download and flash latest GitHub release, then reboot |
| `POST` | `/api/update/upload` | Local firmware upload (multipart field `firmware`), writes to the free OTA partition with on-screen progress, then reboots |
| `POST` | `/api/system/reboot` | Reboot the ViewBuddy |
| `POST` | `/api/system/reset` | Factory reset (`{"confirm":"RESET"}`): clears NVS, boots into hotspot mode |

All JSON API responses include `Cache-Control: no-store` and CORS headers. Static assets are embedded gzip files served with `Content-Encoding: gzip`; the index is served with `Cache-Control: no-cache`. Saving WiFi/printer settings stores values in NVS and reboots automatically shortly after the response, so the browser can show the confirmation first. The firmware reads from `bambutagger-viewbuddy` as hostname.

Legacy paths (`/config/wifi`, `/config/printers`, `/update`, `/save`) redirect to the matching hash route (`/#/network`, `/#/printer`, `/#/firmware`). Unknown paths on the captive hotspot redirect to `http://192.168.4.1/`.

---

## Display UI

The 800×480 touchscreen uses the same dark SpoolBuddy-style layout as BambuTagger-SpoolBuddy: a 40 px header with the BambuTagger wordmark plus WiFi and MQTT icons, a live status strip, and a 48 px bottom tab bar for **Status**, **Printer** and **WiFi**. The content area shows live printer cards, the printer detail view with preview card and Pause/Stop controls, and the WiFi/printer settings screens. While a job is running or paused, the preview card (and the overview cards) alternates every 5 seconds between the FTPS job thumbnail and a live chamber-camera still; if the camera is not reachable, the thumbnail stays visible permanently.

<table>
  <tr>
    <td align="center" width="50%">
      <a href="docs/images/display/status.png"><img src="docs/images/display/status.png" alt="ViewBuddy display Status screen for an active print with progress bar, temperatures, layers, remaining time, job, preview card and Pause/Stop controls" width="380"></a><br>
      <sub><b>Status</b> — single-printer detail with progress, temperatures, layers, job, preview card and Pause/Stop controls</sub>
    </td>
    <td align="center" width="50%">
      <a href="docs/images/display/overview.png"><img src="docs/images/display/overview.png" alt="ViewBuddy display overview grid with four compact printer cards showing state, job, progress, temperatures and remaining time" width="380"></a><br>
      <sub><b>Overview</b> — multi-printer grid with live state, job, progress, temperatures and remaining time</sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%">
      <a href="docs/images/display/printer-settings.png"><img src="docs/images/display/printer-settings.png" alt="ViewBuddy display Printer Settings with printer count and per-printer IP address, serial number and access code fields" width="380"></a><br>
      <sub><b>Printer Settings</b> — printer count and per-printer IP address, serial number and access code</sub>
    </td>
    <td align="center" width="50%">
      <a href="docs/images/display/wifi-settings.png"><img src="docs/images/display/wifi-settings.png" alt="ViewBuddy display WiFi Settings with SSID and password fields, connection status, Firmware Upgrade button and Calibrate/Save buttons" width="380"></a><br>
      <sub><b>WiFi Settings</b> — SSID/password, connection status, firmware upgrade, calibration and save</sub>
    </td>
  </tr>
</table>

Display screenshots show the rendered 800×480 on-device UI (demo data) with the same dark SpoolBuddy layout used by the firmware.

The embedded web UI mirrors the same data and is described under [Web Interface](#web-interface).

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
| Live camera | TLS port 6000, JPEG frame of `mem:/26` (Bambu Studio "Printer Preview"); requires LAN liveview / LAN Only Liveview on the printer |

> [!NOTE]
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
| Hostname | `bambutagger-viewbuddy` (mDNS: `http://bambutagger-viewbuddy.local`) |
| Setup Hotspot | `BambuTagger-ViewBuddy` (WPA2, password `987654321`, `http://192.168.4.1`) |
| MQTT TLS | Yes (port 8883, no cert verify) |

---

## OTA Updates

- **Trigger**: Firmware page in the web UI (or Einstellungen → Firmware-Upgrade on the touchscreen) checks GitHub Releases and installs the latest `BambuTagger-ViewBuddy.ino.bin`
- **Overlay**: Full-screen progress with status text and progress bar during download/flash
- **Endpoint**: `POST /api/update/github` (web UI) or `ota_update.cpp` task (touchscreen)
- **Artifact**: GitHub release asset `BambuTagger-ViewBuddy.ino.bin` written to the inactive OTA partition
- Device auto-reboots after successful flash; WiFi and printer settings in NVS remain intact
- Saving WiFi/printer settings via `PUT /api/config/*` also reboots the ViewBuddy shortly after the response is sent

---

## Project Structure

```
BambuTagger-ViewBuddy/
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
        ├── ui_manager.h/.cpp     # SpoolBuddy-style shell + bottom navigation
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

## License & Disclaimer

This project is licensed under the **GNU Affero General Public License v3.0 (AGPL-3.0)** — see [LICENSE](LICENSE).

Independent community project — not affiliated with or endorsed by Bambu Lab. Bambu Lab and associated marks are trademarks of their respective owners. Use at your own risk; no warranty is provided.

---

<p align="center">
  <sub>Built with ♥ for the 3D-printing community · <a href="https://www.bambutagger.de">bambutagger.de</a> · <a href="https://ko-fi.com/bambutagger">Support on Ko-fi</a></sub>
</p>
