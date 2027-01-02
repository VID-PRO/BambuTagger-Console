<p align="center">
  <img src="Logo/klein.png" alt="BambuTagger" width="220">
</p>

<h1 align="center">BambuTagger-ViewBuddy</h1>

<p align="center">
  <strong>Multi-Drucker-Touchscreen-Dashboard für Bambu Lab Drucker</strong><br>
  ESP32-8048S043 · 800×480 Display · Live-MQTT-Status · eingebettete React/Vite-Weboberfläche
</p>

<p align="center">
  <a href="https://www.bambutagger.de"><img alt="BambuTagger" src="https://img.shields.io/badge/BambuTagger-Project-00C64D?style=flat-square"></a>
  <img alt="Plattform" src="https://img.shields.io/badge/Platform-ESP32--S3-2D2D2D?style=flat-square">
  <img alt="Framework" src="https://img.shields.io/badge/Framework-Arduino-2D2D2D?style=flat-square">
  <img alt="Weboberfläche" src="https://img.shields.io/badge/Web_UI-React_%2B_Vite-61DAFB?style=flat-square">
  <a href="LICENSE"><img alt="Lizenz" src="https://img.shields.io/badge/License-AGPL--3.0-blue?style=flat-square"></a>
  <a href="https://ko-fi.com/bambutagger"><img alt="Ko-fi" src="https://img.shields.io/badge/Ko--fi-Support-FF5E5B?style=flat-square&logo=ko-fi&logoColor=white"></a>
</p>

<p align="center">
  <a href="docs/screenshots/overview.png"><img src="docs/screenshots/overview.png" alt="BambuTagger-ViewBuddy Web-UI-Übersicht mit Live-Druckerkarten, Fortschritt, Temperaturen und Statusleiste" width="760"></a><br>
  <sub><b>Weboberfläche · Übersicht</b> — Live-Druckerkarten mit Fortschritt, Temperaturen und Statusleiste (Demo-Modus).</sub>
</p>

[English](README.md) | **Deutsch**

> [!NOTE]
> Unabhängiges Community-Projekt — nicht mit Bambu Lab verbunden und nicht von Bambu Lab unterstützt. Die Druckerkommunikation bleibt in Ihrem lokalen Netzwerk.

---

## Screenshots

<table>
  <tr>
    <td align="center" width="50%">
      <a href="docs/screenshots/printer.png"><img src="docs/screenshots/printer.png" alt="Druckerkonfiguration für bis zu vier Drucker mit IP, Seriennummer und Zugangscode" width="380"></a><br>
      <sub><b>Druckerkonfiguration</b> — bis zu vier Drucker mit IP/Hostname, Seriennummer und Zugangscode</sub>
    </td>
    <td align="center" width="50%">
      <a href="docs/screenshots/network.png"><img src="docs/screenshots/network.png" alt="Netzwerkeinstellungen mit WLAN-Status, RSSI, Hostname, Hotspot-Informationen und Zugangsdaten" width="380"></a><br>
      <sub><b>Netzwerk &amp; Hotspot</b> — WLAN-Status, Signal, Hostname, Hotspot-Informationen und Zugangsdaten</sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%">
      <a href="docs/screenshots/guide.png"><img src="docs/screenshots/guide.png" alt="Schritt-für-Schritt-Einrichtungsanleitung für WLAN, Drucker und Firmware-Updates" width="380"></a><br>
      <sub><b>Einrichtungsanleitung</b> — WLAN-, Drucker- und Firmware-Einrichtung mit Fehlerbehebung</sub>
    </td>
    <td align="center" width="50%">
      <a href="docs/screenshots/firmware.png"><img src="docs/screenshots/firmware.png" alt="Firmware-Seite mit Geräteinformationen, Speichernutzung, GitHub-Release-Prüfung und OTA-Installation" width="380"></a><br>
      <sub><b>Firmware, OTA &amp; Diagnose</b> — Geräteinformationen, Speicher, GitHub-Release-Prüfung, OTA-Installation, Neustart und Reset</sub>
    </td>
  </tr>
</table>

Die Screenshots stammen aus dem integrierten Demo-Modus (`?demo=1`) der eingebetteten Weboberfläche.

---

## Funktionen

| Kategorie | Details |
|----------|---------|
| **Multi-Drucker** | Bis zu 4 Drucker auf einem Bildschirm; Rasterübersicht + Vollbild-Detailansicht pro Drucker |
| **Live-MQTT** | Verbindet sich direkt mit jedem Drucker im LAN (keine Cloud); Düsen-/Bett-/Bauraumtemperaturen, Fortschritt, Schichten, Restzeit, Geschwindigkeit |
| **Vorschaubild & Kamera** | Lädt das Druck-Vorschaubild über FTPS und zeigt es auf Rasterkarten, Detailansichten und im Web-Dashboard an; während Druck/Pause/Fertig wechselt es alle 5 s mit einem Live-Bauraumkamera-Standbild (TLS-Port 6000, `mem:/26`, wie bei Knomi) und fällt dauerhaft auf das Vorschaubild zurück, wenn die Kamera nicht verfügbar ist |
| **Weboberfläche** | Moderne deutsche Oberfläche (Übersicht, Drucker, Netzwerk, Anleitung, Firmware), eingebettet als gzip-Assets; Live-Druckerkarten, WLAN + bis zu 4 Drucker, Demo-Modus, responsiv |
| **OTA-Updates** | Ein-Klick-Firmware-Update von GitHub Releases über Weboberfläche oder Touchscreen mit Fortschrittsanzeige |
| **Persistente Konfiguration** | Alle Einstellungen im ESP32-NVS gespeichert, überstehen Neustarts, rückwärtskompatible Migration vom Ein-Drucker-Format |
| **Display-UI** | Dunkle Oberfläche im SpoolBuddy-Stil mit Kopfleiste, Statusleiste und unterer Navigation (Status / Drucker / WLAN); kapazitiver Touch |

---

## Hardware

<p align="center">
  <img src="Pics/main.jpg" alt="BambuTagger-ViewBuddy 800x480 Display-UI mit dem Status-Bildschirm für einen laufenden Druck" width="420"><br>
  <sub>BambuTagger-ViewBuddy Display-UI auf dem Sunton ESP32-8048S043 (800×480 Touchdisplay) — Status-Bildschirm</sub>
</p>

### Stückliste

| Komponente | Hinweise | Kaufen |
|-----------|-------|-----|
| **Sunton ESP32-8048S043** | ESP32-S3, 800×480 RGB, GT911-Touch | https://www.aliexpress.com/item/1005006032801470.html |

### Technische Daten

| Komponente | Details |
|-----------|---------|
| MCU | ESP32-S3 (240 MHz, Dual-Core) |
| Display | 800 × 480 RGB (16 Bit), ~60 fps |
| Touch | GT911 (kapazitiv, I²C) |
| PSRAM | 8 MB OPI (für Framebuffer + Vorschaubild-Dekodierung) |
| Flash | 16 MB |

---

## Software

### Erforderliche Bibliotheken (PlatformIO)

| Bibliothek | Version | Zweck |
|---------|---------|---------|
| `LovyanGFX` | ^1.1.16 | Display-Treiber + Bilddekodierung |
| `LVGL` | ^8.3.11 | UI-Framework |
| `PubSubClient` | ^2.8 | MQTT-Client |
| `ArduinoJson` | ^7.0.4 | JSON-Parsing |
| `mbedTLS` | integriert | TLS für MQTT + FTPS |

### Build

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

#### Eingebettete Weboberfläche neu erstellen

Die gebauten Web-Assets (`src/ui/web_assets.cpp` / `.h`) sind eingecheckt, daher bauen PlatformIO und der GitHub-Workflow die Firmware ohne Node.js. Nur nach Änderungen an Dateien unter `web/` neu erstellen:

```bash
cd web
npm install
npm run build
cd ..
python scripts/embed_web.py
```

`web/node_modules/` und `web/dist/` sind von Git ignoriert. Das Skript bettet alle Dateien aus `web/dist` als gzip-komprimierte Assets ein und aktualisiert `WEB_BUILD_ID`.

### Board-Einstellungen (platformio.ini)

| Einstellung | Wert |
|---------|-------|
| Board | `esp32-s3-devkitc-1` |
| Flash-Größe | 16 MB |
| PSRAM | OPI (Octal) |
| Partition Scheme | `huge_app_ota.csv` (16 MB Flash, 2 × 2 MB OTA-Slots) |

---

## Weboberfläche

Öffnen Sie einen Browser unter `http://bambutagger-viewbuddy.local` (mDNS) oder der Geräte-IP, die in der Seitenleiste / im seriellen Log angezeigt wird. Im Einrichtungsmodus ohne gespeicherte WLAN-Zugangsdaten öffnet der ViewBuddy den WPA2-Hotspot **BambuTagger-ViewBuddy** (Passwort `987654321`) und stellt dieselbe Weboberfläche unter `http://192.168.4.1` bereit.

Die Oberfläche ist auf Deutsch und passt sich an Desktop und Mobilgeräte an:

| Seite | Beschreibung |
|------|-------------|
| **Übersicht** | Live-Dashboard mit ViewBuddy-Status, WLAN, Statistiken und einer Druckerkarte pro konfiguriertem Drucker (Fortschritt, Restzeit, Temperaturen, Schicht, Geschwindigkeit, Vorschaufenster, das alle 5 s zwischen Vorschaubild und Kamera-Standbild wechselt) |
| **Drucker** | Konfiguration von 1–4 Druckern: IP/Hostname, Seriennummer, Zugangscode und eine optionale **Vorschau-/Kamera-IP** (direkte Druckeradresse für FTPS-Vorschaubild + Kameraport 6000, wenn der ViewBuddy MQTT über einen Proxy/Gateway erreicht). Die Codes werden nur auf dem Gerät gespeichert und nie im Klartext zurückgegeben |
| **Netzwerk** | Aktueller WLAN-/Hotspot-Status und Ändern der 2,4-GHz-WLAN-Zugangsdaten (Speichern & Neustart) |
| **Anleitung** | Schritt-für-Schritt-Einrichtung, Verbindungsdaten und Fehlerbehebung |
| **Firmware** | Systeminformationen, Speichernutzung, GitHub-Release-Prüfung, Ein-Klick-OTA-Update, Neustart und Werksreset |

### Demo-Modus & Remote-Verbindung

- Öffnen Sie `http://<device>/…?demo=1` (oder öffnen Sie die gebaute `index.html` ohne Gerät), um die Oberfläche mit simulierten Druckern und Einstellungen zu betreiben.
- Im Demo-Modus verbindet **Mit Gerät verbinden** den Browser mit einer echten ViewBuddy im selben Netzwerk (die Firmware aktiviert CORS für `/api/*`, inklusive `OPTIONS`-Preflight).
- Die angeheftete **ViewBuddy-Status**-Leiste zeigt Verbindungspfad, WLAN/Hotspot, konfigurierte Drucker, Zustand pro Drucker, Adresse, Hostname, Firmware und Laufzeit.

### HTTP-API

| Methode | Endpunkt | Beschreibung |
|--------|----------|-------------|
| `GET` | `/api/meta` | Geräte-Metadaten (Probe für Live-/Demo-Erkennung, auch für Remote-Verbindung genutzt) |
| `GET` | `/api/status` | `meta`, `network`, Live-`printers[]` (gleiche Daten wie das Display) und `ota`-Status |
| `GET` | `/api/config` | Gespeichertes WLAN (SSID, `passSet`, Hostname), Druckeranzahl und Druckereinträge (`accessCodeSet`) |
| `PUT` | `/api/config/wifi` | SSID und optionales Passwort speichern (`{"ssid":"…","pass":"…"}`) → `{rebootRequired, config}` |
| `PUT` | `/api/config/printers` | 1–4 Drucker speichern (`{"count":N,"printers":[{ip,serial,accessCode?,previewIp?}]}`) → `{rebootRequired, config}` |
| `GET` | `/api/thumb?idx=0&t=GEN` | Aktuelles Druck-Vorschaubild als PNG (aus PSRAM) |
| `GET` | `/api/camera?idx=0&t=GEN` | Neuestes Bauraumkamera-Standbild als JPEG (aus PSRAM, aktualisiert während Druck/Pause) |
| `GET` | `/api/release` | Neuestes GitHub-Release prüfen (`{"tag":"v…","update":true|false}`) |
| `POST` | `/api/update/github` | Neuestes GitHub-Release herunterladen und flashen, danach Neustart |
| `POST` | `/api/update/upload` | Lokaler Firmware-Upload (Multipart-Feld `firmware`), schreibt in die freie OTA-Partition mit Bildschirm-Fortschritt, danach Neustart |
| `POST` | `/api/system/reboot` | ViewBuddy neu starten |
| `POST` | `/api/system/reset` | Werksreset (`{"confirm":"RESET"}`): löscht NVS, startet im Hotspot-Modus |

Alle JSON-API-Antworten enthalten `Cache-Control: no-store` und CORS-Header. Statische Assets sind eingebettete gzip-Dateien, die mit `Content-Encoding: gzip` ausgeliefert werden; die Index-Seite wird mit `Cache-Control: no-cache` ausgeliefert. Das Speichern von WLAN-/Druckereinstellungen legt die Werte im NVS ab und startet der ViewBuddy kurz nach der Antwort automatisch neu, damit der Browser zuerst die Bestätigung anzeigen kann. Die Firmware verwendet `bambutagger-viewbuddy` als Hostname.

Alt-Pfade (`/config/wifi`, `/config/printers`, `/update`, `/save`) leiten auf die passende Hash-Route um (`/#/network`, `/#/printer`, `/#/firmware`). Unbekannte Pfade im Captive-Hotspot leiten auf `http://192.168.4.1/` um.

---

## Display-UI

Der 800×480-Touchscreen verwendet dasselbe dunkle Layout im SpoolBuddy-Stil wie BambuTagger-SpoolBuddy: eine 40-px-Kopfleiste mit dem BambuTagger-Schriftzug sowie WLAN- und MQTT-Symbolen, eine Live-Statusleiste und eine 48-px-untere Navigationsleiste für **Status**, **Drucker** und **WLAN**. Der Inhaltsbereich zeigt Live-Druckerkarten, die Drucker-Detailansicht mit Vorschaukarte und Pause/Stop-Steuerung sowie die WLAN-/Drucker-Einstellungsbildschirme. Während ein Auftrag läuft oder pausiert ist, wechselt die Vorschaukarte (und die Übersichtskarten) alle 5 Sekunden zwischen dem FTPS-Auftragsvorschaubild und einem Live-Bauraumkamera-Standbild; ist die Kamera nicht erreichbar, bleibt das Vorschaubild dauerhaft sichtbar.

<table>
  <tr>
    <td align="center" width="50%">
      <a href="docs/images/display/status.png"><img src="docs/images/display/status.png" alt="ViewBuddy-Display Status-Bildschirm für einen laufenden Druck mit Fortschrittsbalken, Temperaturen, Schichten, Restzeit, Auftrag, Vorschaukarte und Pause/Stop-Steuerung" width="380"></a><br>
      <sub><b>Status</b> — Einzel-Drucker-Detail mit Fortschritt, Temperaturen, Schichten, Auftrag, Vorschaukarte und Pause/Stop-Steuerung</sub>
    </td>
    <td align="center" width="50%">
      <a href="docs/images/display/overview.png"><img src="docs/images/display/overview.png" alt="ViewBuddy-Display Übersichtsraster mit vier kompakten Druckerkarten mit Zustand, Auftrag, Fortschritt, Temperaturen und Restzeit" width="380"></a><br>
      <sub><b>Übersicht</b> — Multi-Drucker-Raster mit Live-Zustand, Auftrag, Fortschritt, Temperaturen und Restzeit</sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%">
      <a href="docs/images/display/printer-settings.png"><img src="docs/images/display/printer-settings.png" alt="ViewBuddy-Display Drucker-Einstellungen mit Druckeranzahl sowie IP-Adresse, Seriennummer und Zugangscode pro Drucker" width="380"></a><br>
      <sub><b>Drucker-Einstellungen</b> — Druckeranzahl sowie IP-Adresse, Seriennummer und Zugangscode pro Drucker</sub>
    </td>
    <td align="center" width="50%">
      <a href="docs/images/display/wifi-settings.png"><img src="docs/images/display/wifi-settings.png" alt="ViewBuddy-Display WLAN-Einstellungen mit SSID- und Passwortfeldern, Verbindungsstatus, Firmware-Upgrade-Schaltfläche sowie Kalibrieren-/Speichern-Schaltflächen" width="380"></a><br>
      <sub><b>WLAN-Einstellungen</b> — SSID/Passwort, Verbindungsstatus, Firmware-Upgrade, Kalibrierung und Speichern</sub>
    </td>
  </tr>
</table>

Die Display-Screenshots zeigen die gerenderte 800×480 On-Device-UI (Demo-Daten) mit demselben dunklen SpoolBuddy-Layout, das die Firmware verwendet.

Die eingebettete Weboberfläche spiegelt dieselben Daten und ist unter [Weboberfläche](#weboberfläche) beschrieben.

---

## Druckerverbindung

| Parameter | Wert |
|-----------|-------|
| Protokoll | MQTT über TLS |
| Port | 8883 |
| Benutzername | `bblp` (fest) |
| Passwort | Zugangscode des Druckers |
| Abonnieren | `device/<SERIAL>/report` |
| Veröffentlichen | `device/<SERIAL>/request` |
| Vorschaubild | FTPS (implizites TLS, Port 990) unter `/cache/` |
| Live-Kamera | TLS-Port 6000, JPEG-Frame von `mem:/26` (Bambu Studio "Printer Preview"); erfordert LAN-Liveview / LAN Only Liveview am Drucker |

> [!NOTE]
> Die TLS-Zertifikatsprüfung wird übersprungen — Bambu verwendet ein selbstsigniertes Zertifikat. Die gesamte Kommunikation bleibt in Ihrem lokalen Netzwerk.

---

## Standardwerte der Konfiguration

| Einstellung | Standard |
|---------|---------|
| WLAN-SSID | (leer, verwendet `DEFAULT_WIFI_SSID` in config.h) |
| WLAN-Passwort | (leer, verwendet `DEFAULT_WIFI_PASSWORD` in config.h) |
| Drucker-IP | 192.168.1.100 |
| Drucker-Seriennummer | (leer, verwendet `DEFAULT_BAMBU_SERIAL` in config.h) |
| Zugangscode | (leer, verwendet `DEFAULT_BAMBU_CODE` in config.h) |
| Maximale Druckeranzahl | 4 |
| Hostname | `bambutagger-viewbuddy` (mDNS: `http://bambutagger-viewbuddy.local`) |
| Einrichtungs-Hotspot | `BambuTagger-ViewBuddy` (WPA2, Passwort `987654321`, `http://192.168.4.1`) |
| MQTT TLS | Ja (Port 8883, keine Zertifikatsprüfung) |

---

## OTA-Updates

- **Auslöser**: Firmware-Seite in der Weboberfläche (oder Einstellungen → Firmware-Upgrade auf dem Touchscreen) prüft GitHub Releases und installiert die neueste `BambuTagger-ViewBuddy.ino.bin`
- **Overlay**: Bildschirmfüllender Fortschritt mit Statustext und Fortschrittsbalken während Download/Flashen
- **Endpunkt**: `POST /api/update/github` (Weboberfläche) oder `ota_update.cpp`-Task (Touchscreen)
- **Artefakt**: GitHub-Release-Asset `BambuTagger-ViewBuddy.ino.bin`, geschrieben in die inaktive OTA-Partition
- Das Gerät startet nach erfolgreichem Flashen automatisch neu; WLAN- und Druckereinstellungen im NVS bleiben erhalten
- Das Speichern von WLAN-/Druckereinstellungen über `PUT /api/config/*` startet der ViewBuddy ebenfalls kurz nach dem Senden der Antwort neu

---

## Projektstruktur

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

## Fehlerbehebung

| Symptom | Lösung |
|---------|-----|
| Display bleibt schwarz | Hintergrundbeleuchtungs-Pin (GPIO 2) und PSRAM-Zuweisung prüfen |
| Touch reagiert nicht | GT911-I²C-Adresse kann `0x14` statt `0x5D` sein — in `display_driver.h` ändern |
| MQTT verbindet nicht | Drucker-IP, Seriennummer und Zugangscode prüfen; sicherstellen, dass sich der Drucker im selben LAN befindet |
| Vorschaubild fehlt | Manche Firmware-Versionen liefern andere Pfade; Serieller-Monitor-Logs prüfen |
| PSRAM-Zuweisung schlägt fehl | Sicherstellen, dass `board_build.psram_type = opi` und `board_build.arduino.memory_type = qio_opi` in platformio.ini gesetzt sind |

---

## Danksagungen & Referenzen

- [Bambu-Research-Group/RFID-Tag-Guide](https://github.com/Bambu-Research-Group/RFID-Tag-Guide)
- Display-Bibliothek: [LovyanGFX](https://github.com/lovyan03/LovyanGFX)
- UI-Framework: [LVGL](https://lvgl.io/)
- MQTT-Client: [PubSubClient](https://github.com/knolleary/pubsubclient)

---

## Lizenz & Haftungsausschluss

Dieses Projekt ist unter der **GNU Affero General Public License v3.0 (AGPL-3.0)** lizenziert — siehe [LICENSE](LICENSE).

Unabhängiges Community-Projekt — nicht mit Bambu Lab verbunden und nicht von Bambu Lab unterstützt. Bambu Lab und zugehörige Marken sind Marken ihrer jeweiligen Inhaber. Nutzung auf eigene Gefahr; es wird keine Gewährleistung übernommen.

---

<p align="center">
  <sub>Mit ♥ für die 3D-Druck-Community gebaut · <a href="https://www.bambutagger.de">bambutagger.de</a> · <a href="https://ko-fi.com/bambutagger">Unterstützung über Ko-fi</a></sub>
</p>
