/**
 * main.cpp — BambuTagger-ViewBuddy for ESP32-8048S043
 *
 * Architecture:
 *   Core 0 (FreeRTOS task): WiFi, MQTT, FTP thumbnail fetch, sysman
 *   Core 1 (Arduino loop):  LVGL tick + render (explicit ARDUINO_RUNNING_CORE=1)
 *
 *   WiFi.begin() temporarily pauses LVGL rendering via g_lvgl_paused
 *   to avoid PSRAM bus contention between RGB DMA and WiFi crypto.
 *
 * Task flow:
 *   1. Boot → display init → show splash
 *   2. Load credentials from NVS (fallback to config.h defaults)
 *   3. Connect WiFi → connect Bambu MQTT
 *   4. On each status push: update UI
 *   5. On new job detected: fetch thumbnail via FTPS (separate task)
 */

#include <Arduino.h>
#include <WiFi.h>
#include <Preferences.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <freertos/semphr.h>
#include <hal/gdma_ll.h>
#include <soc/gdma_channel.h>

#include "config.h"
#include "display/display_driver.h"
#include "display/touch_calibration.h"
#include "wifi_portal.h"
#include "bambu/bambu_client.h"
#include "bambu/bambu_tls_client.h"
#include "bambu/ftps_client.h"
#include "bambu/camera.h"
#include "ui/ui_manager.h"
#include "ui/ui_theme.h"
#include "ui/logo_wordmark.h"
#include "ui/web_dashboard.h"
#include "ota_update.h"
#include "sysman.h"

// ── Global LCD instance (declared extern in display_driver.h) ─
LGFX lcd;

// Flag set by config screen to trigger calibration from loop()
static volatile bool g_run_calibration = false;

// When true, loop() skips lv_timer_handler() — used to pause LVGL
// rendering during WiFi.begin() so RGB DMA and WiFi don't contend
// for PSRAM bandwidth, preventing display flicker/artifacts.
static volatile bool g_lvgl_paused = false;

// True when running in AP/portal mode (no network task, no UI)
static bool g_portal_mode = false;

// ── Global objects ────────────────────────────────────────────
static UIManager      g_ui;
static BambuClient    g_bambu[MAX_PRINTERS];
static FtpsClient     g_ftp[MAX_PRINTERS];

// Thumbnail state (written by FTP task, read by LVGL task)
static SemaphoreHandle_t g_thumb_mutex = nullptr;
static uint8_t           *g_thumb_buf  = nullptr;   // raw PNG bytes in PSRAM (scratch)
static size_t             g_thumb_sz   = 0;
static lv_img_dsc_t       g_thumb_dsc[MAX_PRINTERS] = {};   // decoded per printer
static uint8_t           *g_thumb_rgb[MAX_PRINTERS] = {};   // decoded RGB565 in PSRAM
static bool               g_thumb_ready= false;     // new frame available
static int                g_thumb_ready_pi = -1;    // printer index for ready frame
static int                g_thumb_fail_pi  = -1;    // printer index whose download failed

// Preview card: alternate every 5 s between the FTPS job thumbnail and the
// live camera still while a job is running/paused/finished (Core 1 only).
static bool           g_thumb_valid[MAX_PRINTERS]  = {};
static volatile uint32_t g_thumb_seq[MAX_PRINTERS] = {};
static uint32_t       g_thumb_ready_seq = 0;      // request generation of ready frame
static char           g_disp_job[MAX_PRINTERS][64] = {};
static uint16_t       g_disp_plate[MAX_PRINTERS] = {};
static PrintState     g_last_state[MAX_PRINTERS]   = {};
static uint8_t        g_preview_src[MAX_PRINTERS]  = {};   // 0 none, 1 thumb, 2 camera
static uint32_t       g_cam_seen_rev[MAX_PRINTERS] = {};
static bool           g_alt_active[MAX_PRINTERS]   = {};
static bool           g_alt_show_cam[MAX_PRINTERS] = {};
static uint32_t       g_alt_phase_ms[MAX_PRINTERS] = {};
static const uint32_t PREVIEW_ALT_MS = 5000;

// ── Deferred LVGL update queue ───────────────────────────────
// MQTT callback enqueues status snapshots; main loop drains them
// inside LV_LOCK so Core 1 never holds the lock, keeping HTTP fast.
struct StatusUpdate {
    int idx;
    PrinterStatus status;
};
static QueueHandle_t g_status_queue = nullptr;

// ── Web dashboard globals ───────────────────────────────────
WebPrinterStatus g_web_status[WEB_DASHBOARD_MAX_PRINTERS] = {};
int              g_web_printer_count = 0;
uint8_t         *g_web_thumb_buf[WEB_DASHBOARD_MAX_PRINTERS] = {};
size_t           g_web_thumb_sz[WEB_DASHBOARD_MAX_PRINTERS] = {};

// Credentials (loaded from NVS)
static char g_wifi_ssid[64]  = DEFAULT_WIFI_SSID;
static char g_wifi_pass[64]  = DEFAULT_WIFI_PASSWORD;
static PrinterConfig g_printer_cfg[MAX_PRINTERS];
static int g_printer_count   = 0;

// ── LVGL mutex (guards lv_* calls from multiple cores) ────────
SemaphoreHandle_t g_lv_mutex = nullptr;

#define LV_LOCK()   xSemaphoreTake(g_lv_mutex, portMAX_DELAY)
#define LV_UNLOCK() xSemaphoreGive(g_lv_mutex)

// ─────────────────────────────────────────────────────────────
// Helpers
// ─────────────────────────────────────────────────────────────
static void loadCredentials() {
    Preferences prefs;
    prefs.begin("bambu_mon", true);

    if (prefs.isKey("wifi_ssid")) {
        prefs.getString("wifi_ssid",  g_wifi_ssid,  sizeof(g_wifi_ssid));
        prefs.getString("wifi_pass",  g_wifi_pass,  sizeof(g_wifi_pass));
    }

    g_printer_count = prefs.getInt("bam_count", 0);
    if (g_printer_count == 0) {
        if (prefs.isKey("bam_ip")) {
            prefs.getString("bam_ip",      g_printer_cfg[0].ip,         sizeof(g_printer_cfg[0].ip));
            prefs.getString("bam_serial",  g_printer_cfg[0].serial,     sizeof(g_printer_cfg[0].serial));
            prefs.getString("bam_code",    g_printer_cfg[0].code,       sizeof(g_printer_cfg[0].code));
            prefs.getString("bam_preview", g_printer_cfg[0].preview_ip, sizeof(g_printer_cfg[0].preview_ip));
            g_printer_count = 1;
        }
    } else {
        for (int i = 0; i < g_printer_count && i < MAX_PRINTERS; i++) {
            char key[16];
            snprintf(key, sizeof(key), "bam_ip_%d", i);
            prefs.getString(key, g_printer_cfg[i].ip, sizeof(g_printer_cfg[i].ip));
            snprintf(key, sizeof(key), "bam_serial_%d", i);
            prefs.getString(key, g_printer_cfg[i].serial, sizeof(g_printer_cfg[i].serial));
            snprintf(key, sizeof(key), "bam_code_%d", i);
            prefs.getString(key, g_printer_cfg[i].code, sizeof(g_printer_cfg[i].code));
            snprintf(key, sizeof(key), "bam_preview_%d", i);
            prefs.getString(key, g_printer_cfg[i].preview_ip, sizeof(g_printer_cfg[i].preview_ip));
        }
    }
    prefs.end();

    if (g_printer_count == 0) {
        strncpy(g_printer_cfg[0].ip,     DEFAULT_BAMBU_IP,     sizeof(g_printer_cfg[0].ip) - 1);
        strncpy(g_printer_cfg[0].serial, DEFAULT_BAMBU_SERIAL, sizeof(g_printer_cfg[0].serial) - 1);
        strncpy(g_printer_cfg[0].code,   DEFAULT_BAMBU_CODE,   sizeof(g_printer_cfg[0].code) - 1);
        g_printer_count = 1;
    }
    g_web_printer_count = g_printer_count;
}

static void connectWifi() {
    log_i("Connecting to WiFi: %s", g_wifi_ssid);
    LV_LOCK(); g_ui.setConnecting(true); LV_UNLOCK();  // orange = connecting
    WiFi.setHostname(VIEWBUDDY_HOSTNAME);
    WiFi.mode(WIFI_STA);

    // Pause LVGL rendering during WiFi.begin() to prevent PSRAM bus
    // contention between RGB DMA (scanning out frame buffer) and
    // WiFi radio init (crypto DMA + PSRAM access).
    g_lvgl_paused = true;
    WiFi.begin(g_wifi_ssid, g_wifi_pass);
    unsigned long t = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - t < 15000) {
        delay(500);
    }
    g_lvgl_paused = false;

    // Modem sleep (radio low-power between beacons) is safe and harmless.
    // NOTE: not a flicker fix by itself — root cause is PSRAM bus contention
    // (flicker worsens under heavy WiFi data like preview downloads; TX-power
    // cuts and modem sleep do not help). See display_driver.h.
    WiFi.setSleep(true);

    if (WiFi.status() == WL_CONNECTED) {
        log_i("WiFi connected: %s", WiFi.localIP().toString().c_str());
        wifi_sta_server_start();  // web UI reachable at device IP
        LV_LOCK(); g_ui.setConnecting(false); LV_UNLOCK(); // green = WiFi up
    } else {
        log_w("WiFi connect timeout");
        // stays orange — will retry in loop
    }
}

// Thumbnail (FTPS) and camera (:6000) talk directly to the printer. When MQTT
// is reached through a proxy/gateway (PrinterConfig::ip), an optional
// preview_ip can point those two services at the real printer address.
static const char *printerPreviewHost(int i) {
    if (i < 0 || i >= MAX_PRINTERS) return "";
    return g_printer_cfg[i].preview_ip[0] ? g_printer_cfg[i].preview_ip : g_printer_cfg[i].ip;
}

static void reconnectAll() {
    if (WiFi.status() != WL_CONNECTED) connectWifi();
    for (int i = 0; i < g_printer_count; i++) {
        g_bambu[i].begin(g_printer_cfg[i].ip, g_printer_cfg[i].serial, g_printer_cfg[i].code);
        g_ftp[i].begin(printerPreviewHost(i), g_printer_cfg[i].code);
    }
}

// ─────────────────────────────────────────────────────────────
// Thumbnail fetch task (runs on Core 1)
// ─────────────────────────────────────────────────────────────
struct ThumbRequest {
    int      printer;
    uint16_t plate;      // currently-printing plate (1-based)
    uint32_t seq;        // generation: results from older requests are dropped
    char     job[64];
    char     gcode[128];
};

static QueueHandle_t    g_thumb_queue          = nullptr;
static TaskHandle_t     g_thumb_task_handle    = nullptr;

static void thumbTask(void *param) {
    ThumbRequest req;
    for (;;) {
        if (xQueueReceive(g_thumb_queue, &req, portMAX_DELAY) != pdTRUE) continue;
        if (req.printer < 0 || req.printer >= MAX_PRINTERS) continue;
        if (req.seq != g_thumb_seq[req.printer]) {
            log_i("Thumb request stale before start, dropped: %s", req.job);
            continue;
        }

        log_i("Fetching thumbnail for printer %d: %s (plate %u)", req.printer, req.job, (unsigned)req.plate);

        if (!g_thumb_buf) {
            g_thumb_buf = (uint8_t *)ps_malloc(256 * 1024);
            if (!g_thumb_buf) { log_e("ps_malloc thumb_buf failed"); continue; }
        }

        cameraSetBusy(true);
        size_t png_sz = g_ftp[req.printer].downloadThumbnail(req.job, req.gcode, req.plate, g_thumb_buf, 256*1024);
        cameraSetBusy(false);

        // A newer job/plate request may have arrived while downloading.
        if (req.seq != g_thumb_seq[req.printer]) {
            log_i("Thumbnail result stale after download, dropped: %s", req.job);
            continue;
        }

        // Save thumbnail for web dashboard
        if (png_sz > 0 && png_sz <= WEB_THUMB_MAX_SIZE) {
            if (!g_web_thumb_buf[req.printer]) {
                g_web_thumb_buf[req.printer] = (uint8_t *)ps_malloc(WEB_THUMB_MAX_SIZE);
            }
            if (g_web_thumb_buf[req.printer]) {
                memcpy(g_web_thumb_buf[req.printer], g_thumb_buf, png_sz);
                g_web_thumb_sz[req.printer] = png_sz;
                g_web_status[req.printer].has_thumb = true;
                g_web_status[req.printer].thumb_gen++;
            }
        }
        g_web_printer_count = g_printer_count;

        if (png_sz == 0) {
            log_w("Thumbnail download failed, showing placeholder");
            xSemaphoreTake(g_thumb_mutex, portMAX_DELAY);
            g_thumb_fail_pi = req.printer;
            xSemaphoreGive(g_thumb_mutex);
            continue;
        }
        if (!g_thumb_rgb[req.printer]) {
            g_thumb_rgb[req.printer] = (uint8_t *)ps_malloc(THUMB_W * THUMB_H * 2);
            if (!g_thumb_rgb[req.printer]) { log_e("ps_malloc thumb_rgb failed"); continue; }
        }

        lgfx::LGFX_Sprite sprite(&lcd);
        sprite.setColorDepth(16);
        sprite.setPsram(true);
        if (sprite.createSprite(THUMB_W, THUMB_H)) {
            float scale = 1.0f;
            if (png_sz >= 24) {
                uint32_t png_w = ((uint32_t)g_thumb_buf[16]<<24)|((uint32_t)g_thumb_buf[17]<<16)
                                |((uint32_t)g_thumb_buf[18]<<8)|g_thumb_buf[19];
                uint32_t png_h = ((uint32_t)g_thumb_buf[20]<<24)|((uint32_t)g_thumb_buf[21]<<16)
                                |((uint32_t)g_thumb_buf[22]<<8)|g_thumb_buf[23];
                if (png_w > 0 && png_h > 0) {
                    float sx = (float)THUMB_W / png_w;
                    float sy = (float)THUMB_H / png_h;
                    scale = (sx < sy) ? sx : sy;
                }
            }
            sprite.drawPng(g_thumb_buf, png_sz, 0, 0, THUMB_W, THUMB_H,
                           0, 0, scale, scale, lgfx::datum_t::middle_center);
            sprite.readRect(0, 0, THUMB_W, THUMB_H, (lgfx::rgb565_t *)g_thumb_rgb[req.printer]);
            sprite.deleteSprite();

            if (req.seq != g_thumb_seq[req.printer]) {
                log_i("Thumbnail result stale after decode, dropped: %s", req.job);
                continue;
            }

            lv_img_dsc_t &dsc = g_thumb_dsc[req.printer];
            dsc.header.w   = THUMB_W;
            dsc.header.h   = THUMB_H;
            dsc.header.cf  = LV_COLOR_FORMAT_RGB565;
            dsc.data_size  = THUMB_W * THUMB_H * 2;
            dsc.data       = g_thumb_rgb[req.printer];

            xSemaphoreTake(g_thumb_mutex, portMAX_DELAY);
            g_thumb_ready = true;
            g_thumb_ready_pi = req.printer;
            g_thumb_ready_seq = req.seq;
            xSemaphoreGive(g_thumb_mutex);
        } else {
            log_e("Sprite alloc failed for thumbnail decode");
        }
    }
}

// ─────────────────────────────────────────────────────────────
// Network / MQTT task (Core 1)
// ─────────────────────────────────────────────────────────────
static void networkTask(void *param) {
    loadCredentials();

    g_lvgl_paused = true;
    connectWifi();

    // Configure per-printer status callbacks & start connections
    for (int i = 0; i < g_printer_count; i++) {
        g_bambu[i].onStatus([i](const PrinterStatus &s) {
            // Fill in printer index for the UI
            PrinterStatus sc = s;
            sc.printer_idx = i;
            {
                const char *ser = g_bambu[i].getSerial();
                size_t slen = strlen(ser);
                snprintf(sc.name, sizeof(sc.name), "3DP-%.3s-%.3s",
                         ser, slen >= 3 ? ser + slen - 3 : ser);
            }

            // Update web dashboard status (preserve thumb_gen across resets,
            // and only keep has_thumb when the cached image belongs to the
            // exact same job + plate)
            char prev_job[sizeof(g_web_status[i].job_name)] = {};
            strlcpy(prev_job, g_web_status[i].job_name, sizeof(prev_job));
            uint16_t prev_plate = g_web_status[i].plate_num;
            uint8_t old_gen = g_web_status[i].thumb_gen;
            bool old_thumb = g_web_status[i].has_thumb;
            bool same_thumb = old_thumb && strcmp(prev_job, sc.job_name) == 0 && prev_plate == sc.plate_num;
            g_web_status[i] = {};
            g_web_status[i].thumb_gen = old_gen;
            g_web_status[i].has_thumb = same_thumb;
            if (!same_thumb) g_web_thumb_sz[i] = 0;
            strncpy(g_web_status[i].name,         sc.name,            sizeof(g_web_status[i].name) - 1);
            strncpy(g_web_status[i].state,        sc.state_str,         sizeof(g_web_status[i].state) - 1);
            strncpy(g_web_status[i].job_name,     sc.job_name,        sizeof(g_web_status[i].job_name) - 1);
            g_web_status[i].progress      = sc.progress;
            g_web_status[i].remaining_min = sc.remaining_min;
            g_web_status[i].temp_nozzle   = sc.temp_nozzle;
            g_web_status[i].temp_nozzle_t = sc.temp_nozzle_t;
            g_web_status[i].temp_bed      = sc.temp_bed;
            g_web_status[i].temp_bed_t    = sc.temp_bed_t;
            g_web_status[i].temp_chamber  = sc.temp_chamber;
            g_web_status[i].layer_cur    = sc.layer_cur;
            g_web_status[i].layer_total  = sc.layer_total;
            g_web_status[i].plate_num    = sc.plate_num;
            g_web_status[i].speed_pct    = sc.speed_pct;
            g_web_status[i].wifi_signal  = atoi(sc.wifi_signal);
            g_web_status[i].sd_present   = sc.sd_present;

            if (s.fresh_thumb && strlen(s.job_name) > 0) {
                // Skip when the cached thumbnail really belongs to this
                // job + plate (same_thumb).
                if (same_thumb && g_web_status[i].has_thumb &&
                    strcmp(g_web_status[i].job_name, s.job_name) == 0 &&
                    g_web_status[i].plate_num == s.plate_num) {
                    ((PrinterStatus &)s).fresh_thumb = false;
                } else {
                    ThumbRequest req{};
                    req.printer = i;
                    req.plate   = s.plate_num;   // 0 = unknown, archive selection decides safely
                    req.seq     = ++g_thumb_seq[i];
                    strlcpy(req.job,   s.job_name,   sizeof(req.job));
                    strlcpy(req.gcode, s.gcode_file, sizeof(req.gcode));
                    log_i("MQTT thumb trigger printer=%d job=%s plate=%u seq=%u",
                          i, s.job_name, (unsigned)req.plate, (unsigned)req.seq);
                    BaseType_t qok = g_thumb_queue ? xQueueSend(g_thumb_queue, &req, 0) : pdFALSE;
                    if (qok == pdTRUE) {
                        ((PrinterStatus &)s).fresh_thumb = false;
                    } else {
                        log_w("thumb queue FULL, retrying on next status");
                    }
                }
            }

            // Defer LVGL update to the main loop so Core 1 never holds
            // LV_LOCK, which would block HTTP processing on Core 0. Sent last
            // so the thumbnail generation is already bumped when Core 1
            // invalidates the previous job/plate preview.
            if (g_status_queue) {
                StatusUpdate su;
                su.idx    = i;
                su.status = sc;
                if (xQueueSend(g_status_queue, &su, 0) != pdTRUE) {
                    // Queue full — drop this frame; next one will follow.
                }
            }
        });
        g_bambu[i].begin(g_printer_cfg[i].ip, g_printer_cfg[i].serial, g_printer_cfg[i].code);
        g_ftp[i].begin(printerPreviewHost(i), g_printer_cfg[i].code);
        {
            char name[32];
            snprintf(name, sizeof(name), "Printer %d", i + 1);
            LV_LOCK();
            g_ui.statusScreen(i).setPrinterName(name);
            LV_UNLOCK();
        }
    }

    LV_LOCK();
    g_ui.configWifiScreen().loadValues(g_wifi_ssid, g_wifi_pass);
    g_ui.configPrinterScreen().loadValues(g_printer_cfg, g_printer_count);
    g_ui.setNumPrinters(g_printer_count);
    LV_UNLOCK();

    // Track MQTT data freshness independently of PubSubClient::connected(),
    // which can falsely return false on ESP32 WiFiClientSecure.
    // The status callback below sets this on every incoming MQTT message.
    static unsigned long _last_mqtt_data[MAX_PRINTERS] = {0};

    for (int i = 0; i < g_printer_count; i++) {
        // Update the status callback to also stamp the data timer.
        // We do this by wrapping the callback registered above.
        // Actually, we just read _last_data_time from the BambuClient.
    }

    bool last_wifi_ok = false;
    bool last_mqtt_ok = false;

    for (;;) {
        g_lvgl_paused = true;

        if (WiFi.status() != WL_CONNECTED) {
            connectWifi();
        } else if (!wifi_sta_server_active()) {
            // WiFi connected but the initial connectWifi() timed out before
            // the association completed.  Start the web server now.
            wifi_sta_server_start();
            LV_LOCK(); g_ui.setConnecting(false); LV_UNLOCK();
        }

        // Track MQTT data freshness via the last-received timestamp.
        // This is more reliable than PubSubClient::connected() which can
        // false-negative on ESP32 WiFiClientSecure.
        bool any_mqtt = false;
        for (int i = 0; i < g_printer_count; i++) {
            g_bambu[i].loop();
            // g_bambu[i] updates _last_data_time in _onMessage().
            // If we ever received data on this instance, check freshness.
            if (g_bambu[i].isConnectedOrFresh()) any_mqtt = true;
        }

        // Keep the camera sessions in sync with the print state: the chamber
        // camera is only fetched while printing or paused (Knomi behaviour).
        static unsigned long last_cam_service = 0;
        if (millis() - last_cam_service >= 1000) {
            last_cam_service = millis();
            bool net_ok = (WiFi.status() == WL_CONNECTED);
            for (int i = 0; i < g_printer_count && i < MAX_PRINTERS; i++) {
                const PrinterStatus &st = g_bambu[i].status();
                bool active = net_ok && g_bambu[i].isConnectedOrFresh() &&
                              (st.state == PrintState::RUNNING || st.state == PrintState::PAUSE);
                cameraService(i, active, printerPreviewHost(i), g_printer_cfg[i].code);
            }
        }

        bool wifi_ok = (WiFi.status() == WL_CONNECTED);
        if (wifi_ok != last_wifi_ok || any_mqtt != last_mqtt_ok) {
            LV_LOCK();
            g_ui.setConnecting(!wifi_ok);
            g_ui.setMqttConnected(any_mqtt);
            LV_UNLOCK();
            last_wifi_ok = wifi_ok;
            last_mqtt_ok = any_mqtt;
        }

        g_lvgl_paused = false;
        vTaskDelay(pdMS_TO_TICKS(20));
    }
}

// ─────────────────────────────────────────────────────────────
// Arduino entry points
// ─────────────────────────────────────────────────────────────
// ── Portal mode: LVGL screen shown while AP is active ────────
static void _show_portal_screen() {
    lv_obj_t *scr = lv_obj_create(nullptr);
    lv_obj_set_style_bg_color(scr, UI_COLOR_BG, 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(scr, 0, 0);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    // Header bar (SpoolBuddy style)
    lv_obj_t *hdr = lv_obj_create(scr);
    lv_obj_set_size(hdr, LCD_WIDTH, UI_HEADER_H);
    lv_obj_set_pos(hdr, 0, 0);
    lv_obj_set_style_bg_color(hdr, UI_COLOR_BAR, 0);
    lv_obj_set_style_bg_opa(hdr, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(hdr, 0, 0);
    lv_obj_set_style_radius(hdr, 0, 0);
    lv_obj_set_style_pad_all(hdr, 0, 0);
    lv_obj_clear_flag(hdr, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(hdr, LV_OBJ_FLAG_CLICKABLE);

    lv_obj_t *logo = lv_img_create(hdr);
    lv_img_set_src(logo, &logo_wordmark);
    lv_obj_set_pos(logo, 8, 8);

    lv_obj_t *hdr_title = lv_label_create(hdr);
    lv_label_set_text(hdr_title, "Setup Mode");
    lv_obj_set_style_text_font(hdr_title, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_color(hdr_title, UI_COLOR_TEXT, 0);
    lv_obj_set_style_text_align(hdr_title, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_pos(hdr_title, 130, 10);
    lv_obj_set_size(hdr_title, 548, 20);

    lv_obj_t *hdr_wifi = lv_label_create(hdr);
    lv_label_set_text(hdr_wifi, LV_SYMBOL_WIFI);
    lv_obj_set_style_text_font(hdr_wifi, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(hdr_wifi, UI_COLOR_ACCENT, 0);
    lv_obj_set_style_text_align(hdr_wifi, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_pos(hdr_wifi, 762, 8);
    lv_obj_set_size(hdr_wifi, 28, 24);

    // Instructions card
    lv_obj_t *card = lv_obj_create(scr);
    lv_obj_set_pos(card, 100, 62);
    lv_obj_set_size(card, 600, 370);
    ui_style_card(card, 8);
    lv_obj_set_style_pad_all(card, 20, 0);
    lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(card, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(card, 10, 0);

    lv_obj_t *title = lv_label_create(card);
    lv_label_set_text(title, LV_SYMBOL_WIFI "  Setup Mode");
    lv_obj_set_width(title, lv_pct(100));
    lv_obj_set_style_text_font(title, &lv_font_montserrat_28, 0);
    lv_obj_set_style_text_color(title, UI_COLOR_ACCENT, 0);
    lv_obj_set_style_text_align(title, LV_TEXT_ALIGN_CENTER, 0);

    lv_obj_t *sub = lv_label_create(card);
    lv_label_set_text(sub, "Connect to the hotspot and open the web UI to finish setup.");
    lv_obj_set_width(sub, lv_pct(100));
    lv_obj_set_style_text_font(sub, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(sub, UI_COLOR_MUTED, 0);
    lv_obj_set_style_text_align(sub, LV_TEXT_ALIGN_CENTER, 0);

    struct Step { const char *icon; const char *text; };
    const Step steps[3] = {
        { LV_SYMBOL_WIFI, "WiFi: BambuTagger-ViewBuddy  PW: 987654321" },
        { LV_SYMBOL_DIRECTORY, "Open browser:  http://192.168.4.1" },
        { LV_SYMBOL_SAVE, "Enter WiFi + printer details and tap Save." },
    };
    for (int i = 0; i < 3; i++) {
        lv_obj_t *row = lv_obj_create(card);
        lv_obj_set_size(row, lv_pct(100), 48);
        lv_obj_set_style_bg_color(row, UI_COLOR_CARD_INNER, 0);
        lv_obj_set_style_bg_opa(row, LV_OPA_COVER, 0);
        lv_obj_set_style_border_color(row, UI_COLOR_BORDER, 0);
        lv_obj_set_style_border_width(row, 1, 0);
        lv_obj_set_style_radius(row, 6, 0);
        lv_obj_set_style_shadow_width(row, 0, 0);
        lv_obj_set_style_pad_left(row, 12, 0);
        lv_obj_set_style_pad_right(row, 12, 0);
        lv_obj_set_style_pad_top(row, 0, 0);
        lv_obj_set_style_pad_bottom(row, 0, 0);
        lv_obj_clear_flag(row, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_clear_flag(row, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_style_pad_column(row, 10, 0);

        lv_obj_t *ic = lv_label_create(row);
        lv_label_set_text(ic, steps[i].icon);
        lv_obj_set_style_text_font(ic, &lv_font_montserrat_16, 0);
        lv_obj_set_style_text_color(ic, UI_COLOR_ACCENT, 0);

        lv_obj_t *lbl = lv_label_create(row);
        lv_label_set_text(lbl, steps[i].text);
        lv_obj_set_style_text_font(lbl, &lv_font_montserrat_16, 0);
        lv_obj_set_style_text_color(lbl, UI_COLOR_TEXT, 0);
        lv_obj_set_flex_grow(lbl, 1);
    }

    // Status strip
    lv_obj_t *st = lv_obj_create(scr);
    lv_obj_set_size(st, LCD_WIDTH, UI_STATUS_H);
    lv_obj_set_pos(st, 0, LCD_HEIGHT - UI_STATUS_H);
    lv_obj_set_style_bg_color(st, UI_COLOR_BAR, 0);
    lv_obj_set_style_bg_opa(st, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(st, UI_COLOR_BORDER, 0);
    lv_obj_set_style_border_width(st, 1, 0);
    lv_obj_set_style_radius(st, 0, 0);
    lv_obj_set_style_pad_all(st, 0, 0);
    lv_obj_clear_flag(st, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(st, LV_OBJ_FLAG_CLICKABLE);

    lv_obj_t *led = lv_obj_create(st);
    lv_obj_set_size(led, 8, 8);
    lv_obj_set_style_radius(led, 4, 0);
    lv_obj_set_style_bg_color(led, UI_COLOR_ACCENT_DARK, 0);
    lv_obj_set_style_bg_opa(led, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(led, 0, 0);
    lv_obj_set_style_pad_all(led, 0, 0);
    lv_obj_clear_flag(led, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(led, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_align(led, LV_ALIGN_LEFT_MID, 10, 0);

    lv_obj_t *status = lv_label_create(st);
    lv_label_set_text(status, "Setup Hotspot ready - Passwort: 987654321");
    lv_obj_set_style_text_font(status, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(status, UI_COLOR_ACCENT, 0);
    lv_obj_set_style_text_align(status, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_size(status, LCD_WIDTH, UI_STATUS_H - 2);
    lv_obj_center(status);

    lv_scr_load(scr);
}

// Boost the RGB panel's GDMA TX channel priority + weight to the maximum so the
// continuous PSRAM frame-buffer scanout always wins DDRAM bus arbitration over
// WiFi / SPI / CPU traffic. Root cause of the flicker: heavy WiFi data (e.g.
// preview downloads) starves the RGB DMA of PSRAM bandwidth (radio-off removes
// the flicker; TX power and modem sleep do not; downloads make it worse).
extern "C" void gdma_ll_tx_set_priority(gdma_dev_t *dev, uint32_t channel, uint32_t prio);
extern "C" void gdma_ll_tx_set_weight(  gdma_dev_t *dev, uint32_t channel, uint32_t weight);
static void boost_rgb_dma_priority() {
    for (int ch = 0; ch < SOC_GDMA_PAIRS_PER_GROUP; ch++) {
        if (GDMA.channel[ch].out.peri_sel.sel == SOC_GDMA_TRIG_PERIPH_LCD0) {
            gdma_ll_tx_set_priority(&GDMA, ch, 0xF);
            gdma_ll_tx_set_weight(  &GDMA, ch, 0xF);
            log_i("LCD RGB DMA channel %d priority boosted", ch);
            return;
        }
    }
    log_w("LCD RGB DMA channel not found");
}

void setup() {
    Serial.begin(115200);
    log_i("BambuTagger-ViewBuddy booting…");

    // Initialise display + LVGL
    display_init();

    // Boost RGB scanout DMA priority (fixes WiFi-induced flicker)
    boost_rgb_dma_priority();

    // Load touch calibration from NVS (applies immediately to s_tcal).
    touch_cal_load();

    // First-boot calibration wizard: runs if no valid NVS data exists.
    // Uses LGFX direct draw; LVGL tasks have not started yet — safe to block.
    if (!touch_cal_has()) {
        log_i("No touch calibration found — running first-boot wizard");
        touch_cal_run(lcd);
    }

    // Mutexes
    g_lv_mutex     = xSemaphoreCreateMutex();
    g_thumb_mutex  = xSemaphoreCreateMutex();
    g_status_queue = xQueueCreate(8, sizeof(StatusUpdate));
    sysman_init();

    // mbedTLS allocation strategy
    // --------------------------
    // Globally redirect mbedTLS heap allocations to PSRAM so that the MQTT,
    // FTPS control and FTPS data TLS contexts don't exhaust internal SRAM.
    // WiFiClientSecure/esp-tls's own DMA (esp-aes) allocations bypass the
    // calloc redirect because they use heap_caps_malloc(MALLOC_CAP_DMA).
    // This is the original configuration under which MQTT + FTPS worked.
    mbedtls_platform_set_calloc_free(ps_mbedtls_calloc, ps_mbedtls_free);

    // ── Check for saved WiFi credentials ─────────────────────
    if (!wifi_portal_has_credentials()) {
        log_i("No WiFi credentials found — starting setup portal");
        g_portal_mode = true;

        // Start AP
        wifi_portal_start();

        // Show portal instructions on display
        _show_portal_screen();

        log_i("Portal ready — loop() will service HTTP clients");
        return; // skip normal task spawn
    }

    // ── Normal boot ───────────────────────────────────────────

    // Build UI
    g_ui.init();

    // Wire print control buttons (touch → MQTT command) for each printer
    for (int i = 0; i < MAX_PRINTERS; i++) {
        int pi = i;
        g_ui.statusScreen(i).onPause ([pi]() { g_bambu[pi].pause();  });
        g_ui.statusScreen(i).onResume([pi]() { g_bambu[pi].resume(); });
        g_ui.statusScreen(i).onStop  ([pi]() { g_bambu[pi].stop();   });
    }

    // Wire calibrate button from WiFi config screen
    g_ui.onCalibrateWiFi([]() { g_run_calibration = true; });

    // Wire firmware upgrade button from WiFi config screen
    g_ui.onUpgradeWiFi([]() {
        if (ota_is_busy()) {
            LV_LOCK();
            g_ui.configWifiScreen().setStatusText(
                "OTA already in progress", lv_color_hex(0xE74C3C));
            LV_UNLOCK();
            return;
        }
        if (xTaskCreatePinnedToCore(ota_task, "ota_update", 32768,
                                    &g_ui.configWifiScreen(), 1, nullptr, 0)
            != pdPASS) {
            LV_LOCK();
            g_ui.configWifiScreen().setStatusText(
                "Failed to start OTA", lv_color_hex(0xE74C3C));
            LV_UNLOCK();
        }
    });

    // Wire config "save & connect" button from printer config screen
    g_ui.onSaveConnectPrinter([]() {
        loadCredentials();
        reconnectAll();
        g_ui.showOverview();
        g_ui.setNumPrinters(g_printer_count);
    });

    // Spawn network task on Core 0
    g_thumb_queue = xQueueCreate(8, sizeof(ThumbRequest));

    // Spawn live-camera task first (before the network tasks fragment the
    // internal heap) so it reliably gets its stack; it idles until enabled.
    cameraInit();

    xTaskCreatePinnedToCore(networkTask, "network", 12288, nullptr, 2, nullptr, 0);

    // Spawn thumbnail task on Core 0
    xTaskCreatePinnedToCore(thumbTask,   "thumb",   20480, nullptr, 1, &g_thumb_task_handle, 0);

    log_i("Setup complete");
}

// ─────────────────────────────────────────────────────────────
// Preview card: job thumbnail <-> live camera still (Core 1, LV_LOCK held)
// ─────────────────────────────────────────────────────────────
static void previewShowThumb(int pi) {
    if (pi < 0 || pi >= MAX_PRINTERS || !g_thumb_valid[pi]) return;
    g_ui.statusScreen(pi).setThumbnail(&g_thumb_dsc[pi]);
    g_ui.overviewScreen().setThumbnail(pi, &g_thumb_dsc[pi]);
    g_preview_src[pi] = 1;
}

static void previewShowCamera(int pi) {
    if (pi < 0 || pi >= MAX_PRINTERS) return;
    const lv_img_dsc_t *dsc = cameraLockFrame(pi);
    if (!dsc) return;
    g_ui.statusScreen(pi).setThumbnail(dsc);
    g_ui.overviewScreen().setThumbnail(pi, dsc);
    cameraUnlockFrame();
    g_preview_src[pi] = 2;
}

static void previewOnThumbReady(int pi) {
    if (pi < 0 || pi >= MAX_PRINTERS) return;
    g_thumb_valid[pi] = true;
    previewShowThumb(pi);
    g_alt_active[pi]   = false;   // start the 5 s cycle with the thumbnail
    g_alt_show_cam[pi] = false;
}

static void previewOnThumbFailed(int pi) {
    if (pi < 0 || pi >= MAX_PRINTERS) return;
    g_thumb_valid[pi] = false;
    g_alt_active[pi]  = false;
    if (g_preview_src[pi] != 2) {
        g_ui.statusScreen(pi).clearThumbnail();
        g_ui.overviewScreen().clearThumbnail(pi);
        g_preview_src[pi] = 0;
    }
}

// Job or plate changed: drop the previous preview immediately so a preview
// from another plate/job is never shown while the new one is being fetched.
static void previewInvalidate(int pi) {
    if (pi < 0 || pi >= MAX_PRINTERS) return;
    g_thumb_valid[pi] = false;
    g_alt_active[pi]  = false;
    if (g_preview_src[pi] != 2) {
        g_ui.statusScreen(pi).clearThumbnail();
        g_ui.overviewScreen().clearThumbnail(pi);
        g_preview_src[pi] = 0;
    }
}

static void previewAlternate(uint32_t now) {
    int count = g_printer_count;
    if (count < 0) count = 0;
    if (count > MAX_PRINTERS) count = MAX_PRINTERS;
    for (int i = 0; i < count; i++) {
        PrintState st = g_last_state[i];
        bool printLike = (st == PrintState::RUNNING || st == PrintState::PAUSE || st == PrintState::FINISH);

        uint32_t crev = cameraRev(i);
        bool haveCam = (crev > 0) && cameraHasFrame(i);
        if (crev != g_cam_seen_rev[i]) {
            g_cam_seen_rev[i] = crev;
            // Live refresh while the camera still is the visible preview.
            if (haveCam && printLike && g_preview_src[i] == 2) previewShowCamera(i);
        }

        bool wantAlt = printLike && haveCam && g_thumb_valid[i];
        if (wantAlt) {
            if (!g_alt_active[i]) {
                g_alt_active[i]   = true;
                g_alt_phase_ms[i] = now;
                g_alt_show_cam[i] = false;
                if (g_preview_src[i] != 1) previewShowThumb(i);
            } else if ((uint32_t)(now - g_alt_phase_ms[i]) >= PREVIEW_ALT_MS) {
                g_alt_phase_ms[i] = now;
                g_alt_show_cam[i] = !g_alt_show_cam[i];
                if (g_alt_show_cam[i]) previewShowCamera(i);
                else                   previewShowThumb(i);
            }
        } else {
            g_alt_active[i] = false;
            if (printLike && haveCam) {
                if (g_preview_src[i] != 2) previewShowCamera(i);  // no thumbnail: camera only
            } else if (g_preview_src[i] == 2) {
                if (g_thumb_valid[i]) {
                    previewShowThumb(i);
                } else {
                    g_ui.statusScreen(i).clearThumbnail();
                    g_ui.overviewScreen().clearThumbnail(i);
                    g_preview_src[i] = 0;
                }
            }
        }
    }
}

void loop() {
    static uint32_t _last_tick = 0;
    uint32_t now = millis();
    lv_tick_inc(now - _last_tick);
    _last_tick = now;

    // ── Portal mode: just drive LVGL + HTTP server ────────────
    if (g_portal_mode) {
        wifi_portal_loop();
        LV_LOCK();
        lv_timer_handler();
        LV_UNLOCK();
        delay(5);
        return;
    }

    // Calibration requested from config screen — run outside LVGL lock
    if (g_run_calibration) {
        g_run_calibration = false;
        LV_LOCK();
        touch_cal_run(lcd);
        lcd.fillScreen(TFT_BLACK);
        LV_UNLOCK();
        LV_LOCK();
        lv_obj_invalidate(lv_scr_act());
        LV_UNLOCK();
        return;
    }

    // Service HTTP first so web UI stays responsive when LVGL lock is contended
    wifi_portal_loop();

    // Core 1: drive LVGL (skip rendering while WiFi.begin() is active
    // on Core 0 to avoid PSRAM bus contention with RGB DMA).
    if (g_lvgl_paused) {
        delay(5);
        return;
    }

    LV_LOCK();

    // Drain at most one deferred status update per frame so HTTP
    // (serviced above, outside the lock) always gets a turn in the
    // next iteration — prevents the web UI from starving when MQTT
    // data arrives faster than LVGL can process it.
    StatusUpdate su;
    if (g_status_queue && xQueueReceive(g_status_queue, &su, 0) == pdTRUE) {
        if (su.idx >= 0 && su.idx < MAX_PRINTERS) {
            g_last_state[su.idx] = su.status.state;
            if (strcmp(g_disp_job[su.idx], su.status.job_name) != 0 ||
                g_disp_plate[su.idx] != su.status.plate_num) {
                strlcpy(g_disp_job[su.idx], su.status.job_name, sizeof(g_disp_job[su.idx]));
                g_disp_plate[su.idx] = su.status.plate_num;
                previewInvalidate(su.idx);
            }
        }
        g_ui.updateStatus(su.idx, su.status);
    }

    bool thumb_ready = false;
    int  thumb_pi    = -1;
    uint32_t thumb_seq = 0;
    int  thumb_fail  = -1;
    xSemaphoreTake(g_thumb_mutex, portMAX_DELAY);
    if (g_thumb_ready) {
        thumb_ready   = true;
        thumb_pi      = g_thumb_ready_pi;
        thumb_seq     = g_thumb_ready_seq;
        g_thumb_ready = false;
        g_thumb_ready_pi = -1;
    }
    if (g_thumb_fail_pi >= 0) {
        thumb_fail      = g_thumb_fail_pi;
        g_thumb_fail_pi = -1;
    }
    xSemaphoreGive(g_thumb_mutex);

    if (thumb_ready && thumb_pi >= 0) {
        if (thumb_pi < MAX_PRINTERS && thumb_seq == g_thumb_seq[thumb_pi]) {
            log_i("Pushing thumb to screens printer=%d", thumb_pi);
            previewOnThumbReady(thumb_pi);
        } else {
            log_i("Thumbnail result stale at display, dropped (printer=%d seq=%u)",
                  thumb_pi, (unsigned)thumb_seq);
        }
    }
    if (thumb_fail >= 0) previewOnThumbFailed(thumb_fail);

    previewAlternate((uint32_t)millis());

    lv_timer_handler();
    LV_UNLOCK();

    delay(5);
}

// ─────────────────────────────────────────────────────────────
// OTA display overlay — shows progress on-screen when firmware
// update is triggered from the web UI (/update endpoint)
// ─────────────────────────────────────────────────────────────
static lv_obj_t *_ota_overlay     = nullptr;
static lv_obj_t *_ota_bar         = nullptr;
static lv_obj_t *_ota_msg         = nullptr;

void ota_display_begin() {
    LV_LOCK();
    lv_timer_handler();
    if (!_ota_overlay) {
        _ota_overlay = lv_obj_create(lv_scr_act());
        lv_obj_set_size(_ota_overlay, LCD_WIDTH, LCD_HEIGHT);
        lv_obj_set_pos(_ota_overlay, 0, 0);
        lv_obj_set_style_bg_color(_ota_overlay, UI_COLOR_BG, 0);
        lv_obj_set_style_bg_opa(_ota_overlay, LV_OPA_COVER, 0);
        lv_obj_set_style_border_width(_ota_overlay, 0, 0);
        lv_obj_set_style_pad_all(_ota_overlay, 0, 0);
        lv_obj_clear_flag(_ota_overlay, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_move_foreground(_ota_overlay);

        // Header bar
        lv_obj_t *hdr = lv_obj_create(_ota_overlay);
        lv_obj_set_size(hdr, LCD_WIDTH, UI_HEADER_H);
        lv_obj_set_pos(hdr, 0, 0);
        lv_obj_set_style_bg_color(hdr, UI_COLOR_BAR, 0);
        lv_obj_set_style_bg_opa(hdr, LV_OPA_COVER, 0);
        lv_obj_set_style_border_width(hdr, 0, 0);
        lv_obj_set_style_radius(hdr, 0, 0);
        lv_obj_set_style_pad_all(hdr, 0, 0);
        lv_obj_clear_flag(hdr, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_clear_flag(hdr, LV_OBJ_FLAG_CLICKABLE);

        lv_obj_t *logo = lv_img_create(hdr);
        lv_img_set_src(logo, &logo_wordmark);
        lv_obj_set_pos(logo, 8, 8);

        lv_obj_t *hdr_title = lv_label_create(hdr);
        lv_label_set_text(hdr_title, "BambuTagger ViewBuddy");
        lv_obj_set_style_text_font(hdr_title, &lv_font_montserrat_16, 0);
        lv_obj_set_style_text_color(hdr_title, UI_COLOR_TEXT, 0);
        lv_obj_set_style_text_align(hdr_title, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_set_pos(hdr_title, 130, 10);
        lv_obj_set_size(hdr_title, 548, 20);

        // Centered update card
        lv_obj_t *card = lv_obj_create(_ota_overlay);
        lv_obj_set_size(card, 500, 200);
        lv_obj_center(card);
        ui_style_card(card, 8);

        lv_obj_t *title = lv_label_create(card);
        lv_label_set_text(title, "Firmware Update");
        lv_obj_set_width(title, 500);
        lv_obj_set_pos(title, 0, 22);
        lv_obj_set_style_text_font(title, &lv_font_montserrat_28, 0);
        lv_obj_set_style_text_color(title, UI_COLOR_ACCENT, 0);
        lv_obj_set_style_text_align(title, LV_TEXT_ALIGN_CENTER, 0);

        _ota_bar = lv_bar_create(card);
        lv_obj_set_size(_ota_bar, 400, 12);
        lv_obj_set_pos(_ota_bar, 50, 86);
        lv_bar_set_range(_ota_bar, 0, 100);
        lv_bar_set_value(_ota_bar, 0, LV_ANIM_OFF);
        lv_obj_set_style_bg_color(_ota_bar, UI_COLOR_BORDER, 0);
        lv_obj_set_style_bg_opa(_ota_bar, LV_OPA_COVER, 0);
        lv_obj_set_style_bg_color(_ota_bar, UI_COLOR_ACCENT, LV_PART_INDICATOR);
        lv_obj_set_style_bg_opa(_ota_bar, LV_OPA_COVER, LV_PART_INDICATOR);
        lv_obj_set_style_radius(_ota_bar, 6, 0);
        lv_obj_set_style_radius(_ota_bar, 6, LV_PART_INDICATOR);
        lv_obj_set_style_pad_all(_ota_bar, 0, 0);

        _ota_msg = lv_label_create(card);
        lv_label_set_text(_ota_msg, "Receiving firmware…");
        lv_obj_set_size(_ota_msg, 440, 24);
        lv_obj_set_pos(_ota_msg, 30, 122);
        lv_obj_set_style_text_font(_ota_msg, &lv_font_montserrat_16, 0);
        lv_obj_set_style_text_color(_ota_msg, UI_COLOR_TEXT, 0);
        lv_obj_set_style_text_align(_ota_msg, LV_TEXT_ALIGN_CENTER, 0);
        lv_label_set_long_mode(_ota_msg, LV_LABEL_LONG_SCROLL_CIRCULAR);
    } else {
        lv_obj_clear_flag(_ota_overlay, LV_OBJ_FLAG_HIDDEN);
        lv_obj_move_foreground(_ota_overlay);
        lv_bar_set_value(_ota_bar, 0, LV_ANIM_OFF);
        lv_label_set_text(_ota_msg, "Receiving firmware…");
    }
    LV_UNLOCK();
}

void ota_display_progress(int percent, const char *msg) {
    LV_LOCK();
    if (_ota_bar)  lv_bar_set_value(_ota_bar, percent, LV_ANIM_ON);
    if (_ota_msg)  lv_label_set_text(_ota_msg, msg);
    // Called from the blocking HTTP handler (Core 1 loop thread): render now
    // so the progress overlay is visible while the firmware is transferred.
    lv_timer_handler();
    LV_UNLOCK();
}

void ota_display_end() {
    LV_LOCK();
    if (_ota_overlay) {
        lv_obj_add_flag(_ota_overlay, LV_OBJ_FLAG_HIDDEN);
    }
    lv_timer_handler();
    LV_UNLOCK();
}
