#pragma once
/**
 * wifi_portal.h — Setup hotspot + embedded web UI for BambuTagger-ViewBuddy
 *
 * The whole web interface (React/Vite build) is embedded as gzip-compressed
 * assets from ui/web_assets.h. The same SPA is served in AP setup mode and in
 * normal STA mode; it talks to the JSON API below.
 *
 * AP mode  (no credentials in NVS):
 *   Starts soft-AP "BambuTagger-ViewBuddy" → open http://192.168.4.1
 * STA mode (after credentials saved):
 *   Starts the web UI on port 80 at the device's WiFi IP.
 */

#include <WiFi.h>
#include <ESPmDNS.h>
#include <WebServer.h>
#include <Preferences.h>
#include <Update.h>
#include <Arduino.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <esp_ota_ops.h>
#include <esp_partition.h>
#include <esp_timer.h>
#include <string.h>
#include "config.h"
#include "ui/web_dashboard.h"
#include "ui/web_assets.h"
#include "bambu/camera.h"
#include "ota_update.h"

// Forward-declared in main.cpp — show OTA progress on the display
void ota_display_begin();
void ota_display_progress(int percent, const char *msg);
void ota_display_end();

#define PORTAL_AP_SSID  "BambuTagger-ViewBuddy"
#define PORTAL_AP_PASS  "987654321"
#define PORTAL_AP_IP    "192.168.4.1"

static WebServer _portal_server(80);
static bool      _portal_active = false;
static bool      _sta_server_active = false;
static bool      _portal_routes_registered = false;
static bool      _portal_reboot_pending = false;
static uint32_t  _portal_reboot_at = 0;

static void _portal_schedule_reboot(uint32_t delay_ms) {
    _portal_reboot_pending = true;
    _portal_reboot_at = millis() + delay_ms;
}

// Check NVS: returns true if a non-empty SSID has been saved
inline bool wifi_portal_has_credentials() {
    Preferences prefs;
    prefs.begin("bambu_mon", true);
    bool has = prefs.isKey("wifi_ssid") &&
               prefs.getString("wifi_ssid").length() > 0;
    prefs.end();
    return has;
}

static String _portal_hostname() {
    const char *h = WiFi.getHostname();
    return (h && h[0]) ? String(h) : String(VIEWBUDDY_HOSTNAME);
}

// ─────────────────────────────────────────────────────────────
// JSON / CORS helpers
// ─────────────────────────────────────────────────────────────

static void _portal_cors_headers() {
    _portal_server.sendHeader("Access-Control-Allow-Origin", "*");
    _portal_server.sendHeader("Access-Control-Allow-Methods", "GET, POST, PUT, OPTIONS");
    _portal_server.sendHeader("Access-Control-Allow-Headers", "Content-Type");
    _portal_server.sendHeader("Access-Control-Max-Age", "600");
    _portal_server.sendHeader("Cache-Control", "no-store");
}

static void _portal_send_json(int code, const String &json) {
    _portal_cors_headers();
    _portal_server.send(code, "application/json; charset=utf-8", json);
}

static void _portal_send_error(int code, const char *message) {
    JsonDocument doc;
    doc["error"] = message;
    String out;
    serializeJson(doc, out);
    _portal_send_json(code, out);
}

static void _portal_redirect(const char *location) {
    _portal_server.sendHeader("Location", location, true);
    _portal_server.send(302, "text/html; charset=utf-8",
                        String("<html><body><a href=\"") + location + "\">Weiter</a></body></html>");
}

// ─────────────────────────────────────────────────────────────
// Device / config snapshots
// ─────────────────────────────────────────────────────────────

static void _portal_add_meta(JsonObject o) {
    o["name"] = APP_NAME;
    o["version"] = APP_VERSION;
    o["build"] = __DATE__ " " __TIME__;
    o["chip"] = String(ESP.getChipModel()) + " rev " + String(ESP.getChipRevision());
    o["mac"] = WiFi.macAddress();
    o["uptimeSec"] = static_cast<uint32_t>(esp_timer_get_time() / 1000000ULL);
    o["heapFree"] = ESP.getFreeHeap();
    o["heapTotal"] = ESP.getHeapSize();
    o["psramFree"] = ESP.getFreePsram();
    o["psramTotal"] = ESP.getPsramSize();
    const esp_partition_t *part = esp_ota_get_running_partition();
    o["flashUsed"] = ESP.getSketchSize();
    o["flashTotal"] = part ? part->size : ESP.getFreeSketchSpace();
    o["webBuild"] = WEB_BUILD_ID;
}

static void _portal_add_network(JsonObject o) {
    bool sta = (WiFi.status() == WL_CONNECTED);
    bool ap = (WiFi.getMode() == WIFI_AP);
    o["mode"] = sta ? "sta" : (ap ? "ap" : "offline");
    o["staConnected"] = sta;
    o["ssid"] = sta ? WiFi.SSID() : String("");
    o["ip"] = sta ? WiFi.localIP().toString() : String("");
    o["rssi"] = sta ? WiFi.RSSI() : 0;
    o["hostname"] = _portal_hostname();
    o["apActive"] = ap;
    o["apSsid"] = ap ? String(PORTAL_AP_SSID) : String("");
    o["apIp"] = ap ? WiFi.softAPIP().toString() : String("");
    o["stationConfigured"] = wifi_portal_has_credentials();
}

static void _portal_read_wifi(String &ssid, bool &passSet) {
    Preferences prefs;
    prefs.begin("bambu_mon", true);
    ssid = prefs.getString("wifi_ssid", "");
    passSet = prefs.getString("wifi_pass", "").length() > 0;
    prefs.end();
}

static String _portal_config_json() {
    String ssid;
    bool passSet = false;
    _portal_read_wifi(ssid, passSet);

    Preferences prefs;
    prefs.begin("bambu_mon", true);
    int count = prefs.getInt("bam_count", 1);
    if (count < 1 || count > MAX_PRINTERS) count = 1;
    bool legacy = (count <= 1 && !prefs.isKey("bam_ip_0"));

    JsonDocument doc;
    JsonObject root = doc.to<JsonObject>();
    JsonObject wifi = root["wifi"].to<JsonObject>();
    wifi["ssid"] = ssid;
    wifi["passSet"] = passSet;
    wifi["hostname"] = _portal_hostname();
    root["printerCount"] = count;

    JsonArray printers = root["printers"].to<JsonArray>();
    for (int i = 0; i < MAX_PRINTERS; i++) {
        String ip, serial, code, previewIp;
        if (legacy) {
            if (i == 0) {
                ip = prefs.getString("bam_ip", "");
                serial = prefs.getString("bam_serial", "");
                code = prefs.getString("bam_code", "");
                previewIp = prefs.getString("bam_preview", "");
            }
        } else {
            char key[16];
            snprintf(key, sizeof(key), "bam_ip_%d", i);
            ip = prefs.getString(key, "");
            snprintf(key, sizeof(key), "bam_serial_%d", i);
            serial = prefs.getString(key, "");
            snprintf(key, sizeof(key), "bam_code_%d", i);
            code = prefs.getString(key, "");
            snprintf(key, sizeof(key), "bam_preview_%d", i);
            previewIp = prefs.getString(key, "");
        }
        JsonObject p = printers.add<JsonObject>();
        p["ip"] = ip;
        p["serial"] = serial;
        p["accessCodeSet"] = code.length() > 0;
        p["previewIp"] = previewIp;
    }
    prefs.end();

    String out;
    serializeJson(doc, out);
    return out;
}

// ─────────────────────────────────────────────────────────────
// API handlers
// ─────────────────────────────────────────────────────────────

static void _handle_api_meta() {
    JsonDocument doc;
    _portal_add_meta(doc.to<JsonObject>());
    String out;
    serializeJson(doc, out);
    _portal_send_json(200, out);
}

static void _handle_api_status() {
    JsonDocument doc;
    JsonObject root = doc.to<JsonObject>();
    _portal_add_meta(root["meta"].to<JsonObject>());
    _portal_add_network(root["network"].to<JsonObject>());

    JsonArray printers = root["printers"].to<JsonArray>();
    int count = g_web_printer_count;
    if (count < 0) count = 0;
    if (count > MAX_PRINTERS) count = MAX_PRINTERS;
    for (int i = 0; i < count; i++) {
        JsonObject p = printers.add<JsonObject>();
        p["idx"]           = i;
        p["name"]          = g_web_status[i].name;
        p["state"]         = g_web_status[i].state;
        p["job_name"]      = g_web_status[i].job_name;
        p["progress"]      = g_web_status[i].progress;
        p["remaining_min"] = g_web_status[i].remaining_min;
        p["temp_nozzle"]   = g_web_status[i].temp_nozzle;
        p["temp_nozzle_t"] = g_web_status[i].temp_nozzle_t;
        p["temp_bed"]      = g_web_status[i].temp_bed;
        p["temp_bed_t"]    = g_web_status[i].temp_bed_t;
        p["temp_chamber"]  = g_web_status[i].temp_chamber;
        p["layer_cur"]     = g_web_status[i].layer_cur;
        p["layer_total"]   = g_web_status[i].layer_total;
        p["plate_num"]     = g_web_status[i].plate_num;
        p["speed_pct"]     = g_web_status[i].speed_pct;
        p["wifi_signal"]   = g_web_status[i].wifi_signal;
        p["sd_present"]    = g_web_status[i].sd_present;
        p["has_thumb"]     = g_web_status[i].has_thumb;
        p["thumb_gen"]     = g_web_status[i].thumb_gen;
        p["has_camera"]    = cameraHasFrame(i);
        p["camera_gen"]    = cameraWebGen(i);
    }

    JsonObject ota = root["ota"].to<JsonObject>();
    ota["active"] = ota_is_busy();
    ota["error"] = "";

    String out;
    serializeJson(doc, out);
    _portal_send_json(200, out);
}

static void _handle_api_config() {
    _portal_send_json(200, _portal_config_json());
}

static void _handle_put_wifi() {
    JsonDocument doc;
    if (deserializeJson(doc, _portal_server.arg("plain"))) {
        _portal_send_error(400, "Ungültige Anfrage.");
        return;
    }

    String ssid;
    if (!doc["ssid"].isNull()) ssid = doc["ssid"].as<String>();
    ssid.trim();
    if (ssid.length() == 0) {
        _portal_send_error(400, "Bitte einen WLAN-Namen angeben.");
        return;
    }
    if (ssid.length() > 32) {
        _portal_send_error(400, "Der WLAN-Name darf maximal 32 Zeichen lang sein.");
        return;
    }

    bool hasPass = !doc["pass"].isNull();
    String pass;
    if (hasPass) {
        pass = doc["pass"].as<String>();
        if (pass.length() > 64) {
            _portal_send_error(400, "Das WLAN-Passwort ist zu lang.");
            return;
        }
    }

    Preferences prefs;
    prefs.begin("bambu_mon", false);
    prefs.putString("wifi_ssid", ssid);
    if (hasPass) prefs.putString("wifi_pass", pass);
    prefs.end();

    String out = String("{\"rebootRequired\":true,\"config\":") + _portal_config_json() + "}";
    _portal_send_json(200, out);
    _portal_schedule_reboot(1200);
}

static void _handle_put_printers() {
    JsonDocument doc;
    if (deserializeJson(doc, _portal_server.arg("plain"))) {
        _portal_send_error(400, "Ungültige Anfrage.");
        return;
    }
    if (doc["count"].isNull() || doc["printers"].isNull() || !doc["printers"].is<JsonArray>()) {
        _portal_send_error(400, "Druckerdaten unvollständig.");
        return;
    }
    int count = doc["count"] | 0;
    if (count < 1 || count > MAX_PRINTERS) {
        _portal_send_error(400, "Ungültige Druckeranzahl.");
        return;
    }
    JsonArray arr = doc["printers"].as<JsonArray>();
    if (arr.isNull() || static_cast<int>(arr.size()) < count) {
        _portal_send_error(400, "Druckerdaten unvollständig.");
        return;
    }

    String ips[MAX_PRINTERS];
    String serials[MAX_PRINTERS];
    String codes[MAX_PRINTERS];
    String previews[MAX_PRINTERS];
    bool hasCode[MAX_PRINTERS] = {};
    bool hasPreview[MAX_PRINTERS] = {};

    for (int i = 0; i < count; i++) {
        JsonObject p = arr[i].as<JsonObject>();
        if (p.isNull()) {
            _portal_send_error(400, "Druckerdaten unvollständig.");
            return;
        }
        if (!p["ip"].isNull()) ips[i] = p["ip"].as<String>();
        if (!p["serial"].isNull()) serials[i] = p["serial"].as<String>();
        ips[i].trim();
        serials[i].trim();
        serials[i].toUpperCase();
        if (ips[i].length() == 0 || ips[i].length() > 63) {
            _portal_send_error(400, "Bitte für jeden Drucker eine gültige IP-Adresse oder einen Hostnamen angeben.");
            return;
        }
        if (serials[i].length() < 3 || serials[i].length() > 31) {
            _portal_send_error(400, "Bitte für jeden Drucker eine gültige Seriennummer angeben.");
            return;
        }
        if (!p["accessCode"].isNull()) {
            String code = p["accessCode"].as<String>();
            code.trim();
            if (code.length() > 32) {
                _portal_send_error(400, "Der Zugangscode ist zu lang.");
                return;
            }
            if (code.length() > 0) {
                codes[i] = code;
                hasCode[i] = true;
            }
        }
        if (!p["previewIp"].isNull()) {
            String preview = p["previewIp"].as<String>();
            preview.trim();
            if (preview.length() > 63 ||
                preview.indexOf(' ') >= 0 || preview.indexOf('/') >= 0 || preview.indexOf('\\') >= 0) {
                _portal_send_error(400, "Ungültige Vorschau-/Kamera-IP (leer lassen oder IP/Hostname angeben).");
                return;
            }
            previews[i] = preview;
            hasPreview[i] = true;
        }
    }

    Preferences prefs;
    prefs.begin("bambu_mon", false);
    // Preserve an access code from the legacy single-printer layout.
    if (!prefs.isKey("bam_code_0") && prefs.isKey("bam_code")) {
        String legacyCode = prefs.getString("bam_code", "");
        if (legacyCode.length() > 0) prefs.putString("bam_code_0", legacyCode);
    }
    prefs.putInt("bam_count", count);
    for (int i = 0; i < count; i++) {
        char key[16];
        snprintf(key, sizeof(key), "bam_ip_%d", i);
        prefs.putString(key, ips[i]);
        snprintf(key, sizeof(key), "bam_serial_%d", i);
        prefs.putString(key, serials[i]);
        if (hasCode[i]) {
            snprintf(key, sizeof(key), "bam_code_%d", i);
            prefs.putString(key, codes[i]);
        }
        if (hasPreview[i]) {
            snprintf(key, sizeof(key), "bam_preview_%d", i);
            prefs.putString(key, previews[i]);
        }
    }
    prefs.end();

    String out = String("{\"rebootRequired\":true,\"config\":") + _portal_config_json() + "}";
    _portal_send_json(200, out);
    _portal_schedule_reboot(1200);
}

static void _handle_api_thumb() {
    int idx = _portal_server.hasArg("idx") ? _portal_server.arg("idx").toInt() : -1;
    if (idx < 0 || idx >= g_web_printer_count || idx >= WEB_DASHBOARD_MAX_PRINTERS ||
        !g_web_thumb_buf[idx] || g_web_thumb_sz[idx] == 0) {
        _portal_server.send(404, "text/plain", "");
        return;
    }
    _portal_server.sendHeader("Cache-Control", "no-cache, no-store, must-revalidate");
    _portal_server.send_P(200, "image/png", (const char *)g_web_thumb_buf[idx], g_web_thumb_sz[idx]);
}

// Latest chamber-camera JPEG still (TLS :6000 mem:/26, fetched while printing).
static void _handle_api_camera() {
    int idx = _portal_server.hasArg("idx") ? _portal_server.arg("idx").toInt() : -1;
    if (idx < 0 || idx >= g_web_printer_count || idx >= MAX_PRINTERS) {
        _portal_server.send(404, "text/plain", "");
        return;
    }
    const uint8_t *data = nullptr;
    uint32_t len = 0;
    if (!cameraLockJpeg(idx, &data, &len) || !data || len == 0) {
        _portal_server.send(404, "text/plain", "");
        return;
    }
    _portal_server.sendHeader("Cache-Control", "no-cache, no-store, must-revalidate");
    _portal_server.send_P(200, "image/jpeg", (const char *)data, len);
    cameraUnlockJpeg();
}

// ─────────────────────────────────────────────────────────────
// GitHub release / OTA
// ─────────────────────────────────────────────────────────────

static bool _portal_is_newer_version(const char *tag, const char *current) {
    const char *ver = tag;
    while (*ver == 'v' || *ver == 'V') ++ver;
    bool update = false;
    int ma, mb;
    const char *a = ver, *b = current;
    while (*a && *b) {
        ma = mb = 0;
        while (*a >= '0' && *a <= '9') ma = ma * 10 + (*a++ - '0');
        while (*b >= '0' && *b <= '9') mb = mb * 10 + (*b++ - '0');
        if (ma != mb) { update = (ma > mb); break; }
        if (*a == '.' || *a == 'v') ++a;
        if (*b == '.' || *b == 'v') ++b;
    }
    if (!update) update = (*a && !*b);
    return update;
}

// Fetch & parse latest release; returns true on success.
static bool _portal_get_latest_release(String &downloadUrl, String &tag) {
    WiFiClientSecure apiClient;
    apiClient.setInsecure();
    HTTPClient apiHttp;
    apiHttp.setTimeout(10000);
    apiHttp.setFollowRedirects(HTTPC_FORCE_FOLLOW_REDIRECTS);
    if (!apiHttp.begin(apiClient, "https://api.github.com/repos/VID-PRO/BambuTagger-ViewBuddy/releases/latest")) {
        return false;
    }
    apiHttp.addHeader("User-Agent", "BambuTagger-ViewBuddy");
    apiHttp.addHeader("Accept", "application/vnd.github+json");
    int code = apiHttp.GET();
    if (code != 200) {
        apiHttp.end();
        return false;
    }
    String body = apiHttp.getString();
    apiHttp.end();

    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, body);
    if (err) return false;

    tag = doc["tag_name"].as<String>();
    if (tag.length() == 0) return false;

    JsonArray assets = doc["assets"].as<JsonArray>();
    for (JsonObject asset : assets) {
        const char *name = asset["name"].as<const char *>();
        if (name && strcmp(name, "firmware.bin") == 0) {
            downloadUrl = asset["browser_download_url"].as<String>();
            break;
        }
    }
    if (downloadUrl.length() == 0) {
        for (JsonObject asset : assets) {
            const char *name = asset["name"].as<const char *>();
            if (name && strcmp(name, "BambuTagger-ViewBuddy.ino.bin") == 0) {
                downloadUrl = asset["browser_download_url"].as<String>();
                break;
            }
        }
    }
    if (downloadUrl.length() == 0) {
        downloadUrl = "https://github.com/VID-PRO/BambuTagger-ViewBuddy/releases/download/"
                    + tag + "/firmware.bin";
    }
    return downloadUrl.length() > 0;
}

static void _handle_api_release() {
    String downloadUrl, tag;
    if (!_portal_get_latest_release(downloadUrl, tag)) {
        _portal_send_error(502, "GitHub-Release konnte nicht abgefragt werden. Bitte WLAN-Verbindung prüfen.");
        return;
    }
    bool update = _portal_is_newer_version(tag.c_str(), APP_VERSION);
    JsonDocument doc;
    doc["tag"] = tag;
    doc["update"] = update;
    String out;
    serializeJson(doc, out);
    _portal_send_json(200, out);
}

static void _handle_update_github() {
    if (ota_is_busy()) {
        _portal_send_error(409, "Auf dem Display läuft bereits ein Firmware-Update.");
        return;
    }

    ota_display_begin();
    ota_display_progress(1, "Neuestes Release wird geladen …");

    String downloadUrl, tag;
    if (!_portal_get_latest_release(downloadUrl, tag)) {
        ota_display_end();
        _portal_send_error(502, "Release-Informationen konnten nicht geladen werden.");
        return;
    }

    ota_display_progress(5, "Download von GitHub …");

    WiFiClientSecure client;
    client.setInsecure();
    HTTPClient http;
    http.setTimeout(30000);
    http.setFollowRedirects(HTTPC_FORCE_FOLLOW_REDIRECTS);
    if (!http.begin(client, downloadUrl)) {
        ota_display_end();
        _portal_send_error(502, "Download-Verbindung fehlgeschlagen.");
        return;
    }
    http.addHeader("User-Agent", "BambuTagger-ViewBuddy");

    int code = http.GET();
    if (code != 200) {
        char msg[80];
        snprintf(msg, sizeof(msg), "Download-Fehler (HTTP %d)", code);
        http.end();
        ota_display_end();
        _portal_send_error(502, msg);
        return;
    }

    int totalSize = http.getSize();
    WiFiClient *stream = http.getStreamPtr();

    uint8_t *buf = (uint8_t *)malloc(1024);
    if (!buf) {
        http.end();
        ota_display_end();
        _portal_send_error(500, "Speicherreservierung fehlgeschlagen.");
        return;
    }

    if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
        free(buf);
        http.end();
        ota_display_end();
        _portal_send_error(500, "Update konnte nicht gestartet werden.");
        return;
    }

    int written = 0;
    int lastPct = -1;
    while (http.connected() && (totalSize <= 0 || written < totalSize)) {
        int avail = stream->available();
        if (avail > 0) {
            int toRead = (avail > 1024) ? 1024 : avail;
            int read = stream->readBytes(buf, toRead);
            if (read <= 0) break;
            if (Update.write(buf, read) != read) {
                free(buf);
                Update.end(false);
                http.end();
                ota_display_end();
                _portal_send_error(500, "Schreiben in den Flash-Speicher fehlgeschlagen.");
                return;
            }
            written += read;
            if (totalSize > 0) {
                int pct = (written * 100) / totalSize;
                if (pct != lastPct && (pct % 10 == 0 || pct == 100)) {
                    lastPct = pct;
                    char msg[64];
                    snprintf(msg, sizeof(msg), "Firmware wird geladen … %d%%", pct);
                    ota_display_progress(pct, msg);
                }
            }
        }
    }
    http.end();
    free(buf);

    ota_display_progress(95, "Firmware wird geschrieben …");

    if (!Update.end(true)) {
        char msg[96];
        snprintf(msg, sizeof(msg), "Update fehlgeschlagen: %s", Update.errorString());
        ota_display_end();
        _portal_send_error(500, msg);
        return;
    }

    ota_display_progress(100, "Update abgeschlossen! Neustart …");

    JsonDocument resp;
    resp["ok"] = true;
    resp["tag"] = tag;
    String out;
    serializeJson(resp, out);
    _portal_send_json(200, out);
    _portal_schedule_reboot(1500);
}

// ─────────────────────────────────────────────────────────────
// Local firmware upload (POST /api/update/upload, multipart field "firmware")
// ─────────────────────────────────────────────────────────────
static bool     _local_ota_uploading = false;
static bool     _local_ota_ok        = false;
static uint32_t _local_ota_size      = 0;
static int      _local_ota_last_pct  = -1;
static char     _local_ota_error[96] = "";

static void _local_ota_fail(const char *fallback) {
    const char *e = Update.errorString();
    if (!e || !e[0]) e = fallback;
    strlcpy(_local_ota_error, e, sizeof(_local_ota_error));
    _local_ota_uploading = false;
    ota_display_end();
}

static void _handle_update_upload() {
    HTTPUpload &upload = _portal_server.upload();

    if (upload.status == UPLOAD_FILE_START) {
        _local_ota_ok       = false;
        _local_ota_size     = 0;
        _local_ota_last_pct = -1;
        _local_ota_error[0] = '\0';
        if (ota_is_busy()) {
            strlcpy(_local_ota_error, "Auf dem Display läuft bereits ein Firmware-Update.",
                    sizeof(_local_ota_error));
            _local_ota_uploading = false;
            return;
        }
        _local_ota_uploading = true;
        ota_display_begin();
        ota_display_progress(1, "Firmware wird empfangen …");
        if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
            _local_ota_fail("Update konnte nicht gestartet werden.");
        }
    } else if (upload.status == UPLOAD_FILE_WRITE) {
        if (!_local_ota_uploading) return;
        if (Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
            _local_ota_fail("Schreiben in den Flash-Speicher fehlgeschlagen.");
            Update.end(false);
            return;
        }
        _local_ota_size += upload.currentSize;
        if (upload.totalSize > 0) {
            int pct = (int)(((uint64_t)_local_ota_size * 100ULL) / upload.totalSize);
            if (pct > 99) pct = 99;
            if (pct != _local_ota_last_pct && (pct % 5 == 0 || _local_ota_last_pct < 0)) {
                _local_ota_last_pct = pct;
                char msg[64];
                snprintf(msg, sizeof(msg), "Firmware wird empfangen … %d%%", pct);
                ota_display_progress(pct, msg);
            }
        }
    } else if (upload.status == UPLOAD_FILE_END) {
        if (!_local_ota_uploading) return;
        if (upload.totalSize > 0) _local_ota_size = upload.totalSize;
        if (Update.end(true)) {
            _local_ota_ok        = true;
            _local_ota_uploading = false;
            ota_display_progress(100, "Update abgeschlossen! Neustart …");
        } else {
            _local_ota_fail("Update fehlgeschlagen.");
        }
    } else if (upload.status == UPLOAD_FILE_ABORTED) {
        Update.end(false);
        _local_ota_uploading = false;
        strlcpy(_local_ota_error, "Upload abgebrochen.", sizeof(_local_ota_error));
        ota_display_end();
    }
    // Let the idle task / WiFi stack breathe while flash sectors are erased.
    delay(1);
}

static void _handle_update_upload_post() {
    if (_local_ota_ok) {
        JsonDocument resp;
        resp["ok"] = true;
        resp["reboot"] = true;
        resp["size"] = _local_ota_size;
        String out;
        serializeJson(resp, out);
        _portal_send_json(200, out);
        _portal_schedule_reboot(1500);
    } else {
        if (_local_ota_uploading) {
            _local_ota_uploading = false;
            ota_display_end();
        }
        _portal_send_error(400, _local_ota_error[0] ? _local_ota_error
                                                    : "Keine Firmware-Datei empfangen.");
    }
}

// ─────────────────────────────────────────────────────────────
// System actions
// ─────────────────────────────────────────────────────────────

static void _handle_system_reboot() {
    _portal_send_json(200, "{\"ok\":true}");
    _portal_schedule_reboot(700);
}

static void _handle_system_reset() {
    JsonDocument doc;
    if (deserializeJson(doc, _portal_server.arg("plain"))) {
        _portal_send_error(400, "Ungültige Anfrage.");
        return;
    }
    String confirm;
    if (!doc["confirm"].isNull()) confirm = doc["confirm"].as<String>();
    confirm.trim();
    confirm.toUpperCase();
    if (confirm != "RESET") {
        _portal_send_error(400, "Bitte die Zurücksetzung mit RESET bestätigen.");
        return;
    }
    Preferences prefs;
    prefs.begin("bambu_mon", false);
    prefs.clear();
    prefs.end();
    _portal_send_json(200, "{\"ok\":true}");
    _portal_schedule_reboot(900);
}

// ─────────────────────────────────────────────────────────────
// Static assets + captive-portal fallback
// ─────────────────────────────────────────────────────────────

static void _portal_serve_asset(const WebAsset *asset) {
    if (!asset || !asset->data || asset->length == 0) {
        _portal_server.send(404, "text/plain", "");
        return;
    }
    bool isIndex = (strcmp(asset->path, "/") == 0 || strcmp(asset->path, "/index.html") == 0);
    _portal_server.sendHeader("Content-Encoding", "gzip");
    _portal_server.sendHeader("Cache-Control", isIndex ? "no-cache" : "public, max-age=3600");
    _portal_server.send_P(200, asset->content_type,
                          reinterpret_cast<const char *>(asset->data),
                          asset->length);
}

static void _handle_not_found() {
    HTTPMethod method = _portal_server.method();
    if (method == HTTP_OPTIONS) {
        _portal_cors_headers();
        _portal_server.send(204, "text/plain", "");
        return;
    }

    String path = _portal_server.uri();
    if (path == "/config" || path == "/config/wifi" || path == "/settings") {
        _portal_redirect("/#/network");
        return;
    }
    if (path == "/config/printers" || path == "/save") {
        _portal_redirect("/#/printer");
        return;
    }
    if (path == "/config/ota" || path == "/update") {
        _portal_redirect("/#/firmware");
        return;
    }

    if (method == HTTP_GET || method == HTTP_HEAD) {
        const WebAsset *asset = webAssetFind(path.c_str());
        if (!asset && path == "/favicon.ico") asset = webAssetFind("/favicon.png");
        if (asset) {
            _portal_serve_asset(asset);
            return;
        }
        if (path.startsWith("/api/")) {
            _portal_send_error(404, "Unbekannter API-Endpunkt.");
            return;
        }
        if (WiFi.getMode() == WIFI_AP) {
            String loc = "http://" + WiFi.softAPIP().toString() + "/";
            _portal_server.sendHeader("Location", loc, true);
            _portal_server.send(302, "text/html; charset=utf-8",
                                String("<html><body><a href=\"") + loc + "\">Continue</a></body></html>");
            return;
        }
        const WebAsset *index = webAssetFind("/");
        if (index) {
            _portal_serve_asset(index);
            return;
        }
    }

    _portal_send_error(404, "Nicht gefunden.");
}

static void _portal_register_routes() {
    if (_portal_routes_registered) return;
    _portal_routes_registered = true;

    _portal_server.on("/api/meta", HTTP_GET, _handle_api_meta);
    _portal_server.on("/api/status", HTTP_GET, _handle_api_status);
    _portal_server.on("/api/config", HTTP_GET, _handle_api_config);
    _portal_server.on("/api/config/wifi", HTTP_PUT, _handle_put_wifi);
    _portal_server.on("/api/config/printers", HTTP_PUT, _handle_put_printers);
    _portal_server.on("/api/thumb", HTTP_GET, _handle_api_thumb);
    _portal_server.on("/api/camera", HTTP_GET, _handle_api_camera);
    _portal_server.on("/api/release", HTTP_GET, _handle_api_release);
    _portal_server.on("/api/update/github", HTTP_POST, _handle_update_github);
    _portal_server.on("/api/update/upload", HTTP_POST, _handle_update_upload_post, _handle_update_upload);
    _portal_server.on("/api/system/reboot", HTTP_POST, _handle_system_reboot);
    _portal_server.on("/api/system/reset", HTTP_POST, _handle_system_reset);
    _portal_server.onNotFound(_handle_not_found);
}

// ─────────────────────────────────────────────────────────────
// Public API
// ─────────────────────────────────────────────────────────────

// mDNS responder so http://bambutagger-viewbuddy.local/ resolves in STA and AP mode
inline void wifi_start_mdns() {
    MDNS.end();
    if (MDNS.begin(VIEWBUDDY_HOSTNAME)) {
        MDNS.addService("http", "tcp", 80);
        log_i("mDNS: http://%s.local/", VIEWBUDDY_HOSTNAME);
    } else {
        log_w("mDNS start failed");
    }
}

// AP mode: start soft-AP + captive portal web server
inline void wifi_portal_start() {
    WiFi.mode(WIFI_AP);
    WiFi.softAPsetHostname(VIEWBUDDY_HOSTNAME);
    WiFi.softAP(PORTAL_AP_SSID, PORTAL_AP_PASS);
    log_i("Portal AP: SSID=%s  IP=%s (WPA2, Passwort %s)", PORTAL_AP_SSID,
          WiFi.softAPIP().toString().c_str(), PORTAL_AP_PASS);
    wifi_start_mdns();

    _portal_register_routes();
    _portal_server.begin();
    _portal_active = true;
}

// STA mode: start web UI on port 80 at the device's WiFi IP
inline void wifi_sta_server_start() {
    if (_sta_server_active) return;
    wifi_start_mdns();
    _portal_register_routes();
    _portal_server.begin();
    _sta_server_active = true;
    log_i("Web UI running at http://%s", WiFi.localIP().toString().c_str());
}

// Call from loop() to service HTTP clients (AP or STA mode)
inline void wifi_portal_loop() {
    if (_portal_active || _sta_server_active)
        _portal_server.handleClient();
    if (_portal_reboot_pending && static_cast<int32_t>(millis() - _portal_reboot_at) >= 0) {
        _portal_reboot_pending = false;
        ESP.restart();
    }
}

inline bool wifi_portal_active()     { return _portal_active; }
inline bool wifi_sta_server_active() { return _sta_server_active; }
