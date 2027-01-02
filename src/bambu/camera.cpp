/**
 * camera.cpp — Bambu Lab printer chamber camera stills for BambuTagger-ViewBuddy.
 *
 * Protocol (TLS :6000, same as Bambu Studio "Printer Preview" / Knomi):
 *   1. login subchannel 0x01: magic 0x0101013F, payload "bblp" + padding +
 *      access code (8 bytes)
 *   2. CTRL setup (mtype 12291): t_av=1, inner mtype 12289
 *   3. FILE_DOWNLOAD (cmdtype 4) of "mem:/26": first reply carries a small
 *      JSON meta blob, all later CTRL_ACK frames are raw JPEG fragments
 *
 * Decoding uses LovyanGFX's JPEG decoder writing into a PSRAM sprite; the
 * result is copied into a double-buffered 240x240 RGB565 buffer so the LVGL
 * task (Core 1) can scale it for the status/overview cards while the next
 * frame is already being fetched/decoded on Core 0.
 */

#include "camera.h"

#include <Arduino.h>
#include <esp_heap_caps.h>
#include <esp_system.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "bambu_tls_client.h"
#include "../config.h"
#include "../display/display_driver.h"

namespace {

constexpr int      CAM_SIZE          = THUMB_W;                 // 240 x 240 RGB565
constexpr size_t   CAM_IMG_BYTES     = (size_t)CAM_SIZE * CAM_SIZE * 2;
constexpr uint16_t CAM_PORT          = 6000;
constexpr size_t   CAM_JPG_MAX       = 200 * 1024;
constexpr size_t   CAM_FRAME_MAX     = 32 * 1024;               // max payload of one :6000 frame
constexpr uint32_t CAM_INTERVAL_MS   = 1500;                   // pause between two camera stills
constexpr uint32_t CAM_WEB_GEN_MS    = 5000;                   // web snapshot generation period
constexpr uint32_t CAM_IO_TIMEOUT_MS = 8000;

constexpr uint32_t MAGIC_LOGIN     = 0x0101013Fu;
constexpr uint32_t MAGIC_LOGIN_ACK = 0x0001013Fu;
constexpr uint32_t MAGIC_CTRL      = 0x0102013Fu;
constexpr uint32_t MAGIC_CTRL_ACK  = 0x0002013Fu;

struct CamStream {
    BambuTlsClient tls;
    bool     open     = false;
    char     host[40] = {};
    char     code[33] = {};
    uint32_t frameSeq = 1;
    uint32_t cmdSeq   = 1;

    void close() {
        if (open) {
            tls.stop();
            open = false;
        }
    }
};

struct CamSlot {
    // Target (guarded by s_mutex)
    char     host[40]   = {};
    char     code[33]   = {};
    bool     enabled    = false;

    // PSRAM buffers (allocated lazily by the camera task)
    uint8_t      *img[2] = {nullptr, nullptr};
    lv_img_dsc_t  dsc[2] = {};
    uint8_t      *jpg    = nullptr;
    uint8_t      *frame  = nullptr;
    uint8_t       activeImg = 0;
    bool          hasFrame  = false;
    volatile uint32_t rev   = 0;
    volatile uint32_t webGen = 0;
    uint32_t      webGenMs  = 0;

    // Raw JPEG snapshot (bytes guarded by s_jpg_mutex)
    uint32_t      jpgLen = 0;

    // Task-private scheduling state
    uint32_t      nextAttemptMs = 0;
    uint32_t      nextFrameMs   = 0;
    CamStream     stream;
};

CamSlot           s_slots[MAX_PRINTERS];
SemaphoreHandle_t s_mutex     = nullptr;
SemaphoreHandle_t s_jpg_mutex = nullptr;
TaskHandle_t      s_task      = nullptr;
volatile bool     s_busy      = false;

// ---------------------------------------------------------------- :6000 protocol

bool readExact(CamStream &c, uint8_t *buf, size_t n, uint32_t timeoutMs) {
    size_t got = 0;
    uint32_t t = millis();
    while (got < n) {
        if (millis() - t > timeoutMs) return false;
        if (c.tls.available()) {
            int r = c.tls.read(buf + got, n - got);
            if (r > 0) {
                got += (size_t)r;
                t = millis();
            } else {
                delay(1);
            }
        } else {
            if (!c.tls.connected()) return false;
            delay(1);
        }
    }
    return true;
}

bool sendFrame(CamStream &c, uint32_t &frameSeq, uint32_t magic, const uint8_t *payload, size_t len) {
    uint32_t vals[4] = {(uint32_t)len, magic, frameSeq++, 0};
    uint8_t hdr[16];
    memcpy(hdr, vals, sizeof(hdr));
    if (c.tls.write(hdr, sizeof(hdr)) != sizeof(hdr)) return false;
    if (len && c.tls.write(payload, len) != len) return false;
    return true;
}

bool readFrame(CamStream &c, uint8_t *buf, uint32_t &payloadLen, uint32_t &magic, uint32_t &seq) {
    uint8_t hdr[16];
    if (!readExact(c, hdr, sizeof(hdr), CAM_IO_TIMEOUT_MS)) return false;
    uint32_t vals[4];
    memcpy(vals, hdr, sizeof(vals));
    payloadLen = vals[0];
    magic      = vals[1];
    seq        = vals[2];
    if (payloadLen > CAM_FRAME_MAX) return false;
    if (payloadLen && !readExact(c, buf, payloadLen, CAM_IO_TIMEOUT_MS)) return false;
    buf[payloadLen] = 0;
    return true;
}

// Find `"key":<int>` in a NUL-terminated JSON snippet; returns fallback if absent.
int jsonInt(const char *json, const char *key, int fallback) {
    const char *p = strstr(json, key);
    if (!p) return fallback;
    p += strlen(key);
    while (*p == ' ' || *p == '\t') p++;
    return atoi(p);
}

bool streamOpen(CamStream &s, const char *host, const char *code, int printerIdx) {
    s.close();
    s.frameSeq = 1;
    s.cmdSeq   = 1;
    log_i("Camera[%d]: connecting to %s:%u", printerIdx, host, (unsigned)CAM_PORT);
    if (!s.tls.connect(host, CAM_PORT, nullptr, 9000, true)) {
        log_w("Camera[%d]: TLS connect to %s:%u failed", printerIdx, host, (unsigned)CAM_PORT);
        return false;
    }

    // 1) login subchannel 0x01: 16-byte header + user[8] + access code[8]
    uint8_t login[16] = {};
    memcpy(login, "bblp", 4);
    for (int i = 0; i < 8 && code[i]; i++) login[8 + i] = (uint8_t)code[i];
    if (!sendFrame(s, s.frameSeq, MAGIC_LOGIN, login, sizeof(login))) {
        s.close();
        return false;
    }
    uint32_t plen = 0, magic = 0, seq = 0;
    if (!readFrame(s, s_slots[printerIdx].frame, plen, magic, seq) || magic != MAGIC_LOGIN_ACK) {
        log_w("Camera[%d]: login rejected (magic=0x%08x)", printerIdx, (unsigned)magic);
        s.close();
        return false;
    }

    // 2) CTRL setup (mtype 12291): t_av=1, inner mtype 12289
    char setup[224];
    uint32_t pid = ((uint32_t)millis() * 2654435761u) ^ (uint32_t)ESP.getEfuseMac();
    snprintf(setup, sizeof(setup),
             "{\"sequence\":0,\"mtype\":12291,\"req\":{\"t_av\":1,\"mtype\":12289,\"peer_t\":3,"
             "\"pid\":\"%08x\",\"ver\":\"02.03.00.00\"}}",
             (unsigned)pid);
    if (!sendFrame(s, s.frameSeq, MAGIC_CTRL, (const uint8_t *)setup, strlen(setup))) {
        s.close();
        return false;
    }
    if (!readFrame(s, s_slots[printerIdx].frame, plen, magic, seq) || magic != MAGIC_CTRL_ACK) {
        log_w("Camera[%d]: setup failed (magic=0x%08x)", printerIdx, (unsigned)magic);
        s.close();
        return false;
    }
    char js[256];
    size_t jl = plen < sizeof(js) - 1 ? plen : sizeof(js) - 1;
    memcpy(js, s_slots[printerIdx].frame, jl);
    js[jl] = 0;
    if (jsonInt(js, "\"result\":", -1) != 0) {
        log_w("Camera[%d]: setup rejected: %.80s", printerIdx, js);
        s.close();
        return false;
    }
    s.open = true;
    strlcpy(s.host, host, sizeof(s.host));
    strlcpy(s.code, code, sizeof(s.code));
    log_i("Camera[%d]: :6000 session ready", printerIdx);
    return true;
}

// FILE_DOWNLOAD (cmdtype 4) of mem:/26 -> latest chamber-camera JPEG.
size_t camFetch(CamStream &s, uint8_t *frame, uint8_t *out, size_t maxBytes, int printerIdx) {
    char cmd[192];
    snprintf(cmd, sizeof(cmd),
             "{\"mtype\":12289,\"cmdtype\":4,\"sequence\":%u,\"req\":{\"path\":\"mem:/26\",\"offset\":0}}",
             (unsigned)s.cmdSeq++);
    if (!sendFrame(s, s.frameSeq, MAGIC_CTRL, (const uint8_t *)cmd, strlen(cmd))) return 0;

    size_t got = 0;
    for (int guard = 0; guard < 80; guard++) {
        uint32_t plen = 0, magic = 0, seq = 0;
        if (!readFrame(s, frame, plen, magic, seq)) {
            log_w("Camera[%d]: frame read timeout", printerIdx);
            return 0;
        }
        if (magic != MAGIC_CTRL_ACK) continue;

        // JSON prefix = first balanced {...} object; binary payload follows \n\n
        const char *text = (const char *)frame;
        int depth = 0, jend = -1;
        bool inStr = false;
        for (uint32_t i = 0; i < plen; i++) {
            char ch = text[i];
            if (ch == '"' && (i == 0 || text[i - 1] != '\\')) inStr = !inStr;
            else if (!inStr) {
                if (ch == '{') depth++;
                else if (ch == '}') {
                    if (--depth == 0) {
                        jend = (int)i + 1;
                        break;
                    }
                }
            }
        }
        if (jend <= 0) {
            log_w("Camera[%d]: malformed reply frame (%u bytes)", printerIdx, (unsigned)plen);
            return 0;
        }
        char js[384];
        size_t jl = (size_t)jend < sizeof(js) - 1 ? (size_t)jend : sizeof(js) - 1;
        memcpy(js, frame, jl);
        js[jl] = 0;

        size_t binOff = (size_t)jend;
        if (binOff + 1 < plen && frame[binOff] == '\n' && frame[binOff + 1] == '\n') binOff += 2;
        else if (binOff + 3 < plen && frame[binOff] == '\r' && frame[binOff + 1] == '\n' &&
                 frame[binOff + 2] == '\r' && frame[binOff + 3] == '\n') binOff += 4;
        size_t binLen = plen > binOff ? plen - binOff : 0;

        // The first reply carries a 12-byte JSON meta blob (mem_dl_param_size)
        // that is not part of the JPEG; all later frames are raw JPEG fragments.
        bool metaBlob = strstr(js, "mem_dl_param_size") != nullptr;
        if (binLen && !metaBlob) {
            if (got + binLen > maxBytes) {
                log_w("Camera[%d]: JPEG exceeds buffer (%u + %u)", printerIdx, (unsigned)got, (unsigned)binLen);
                return 0;
            }
            memcpy(out + got, frame + binOff, binLen);
            got += binLen;
        }

        int result = jsonInt(js, "\"result\":", -1);
        if (result == 1) continue;
        if (result == 0) {
            int total = jsonInt(js, "\"total\":", -1);
            if (total > 0 && (size_t)total != got) {
                log_w("Camera[%d]: size mismatch (got %u, want %d)", printerIdx, (unsigned)got, total);
                return 0;
            }
            return got;
        }
        log_w("Camera[%d]: download failed (result=%d)", printerIdx, result);
        return 0;
    }
    return 0;
}

// ---------------------------------------------------------------- JPEG decode

bool decodeJpeg(const uint8_t *jpg, size_t len, uint8_t *dst) {
    if (len < 4 || jpg[0] != 0xFF || jpg[1] != 0xD8) return false;

    // Read image size from the SOF marker.
    int w = 0, h = 0;
    size_t i = 2;
    while (i + 9 < len) {
        if (jpg[i] != 0xFF) {
            i++;
            continue;
        }
        uint8_t m = jpg[i + 1];
        if (m == 0xD8 || m == 0x01 || (m >= 0xD0 && m <= 0xD7)) {
            i += 2;
            continue;
        }
        if (m == 0xD9 || m == 0xDA) break;
        size_t seglen = ((size_t)jpg[i + 2] << 8) | jpg[i + 3];
        if (seglen < 2 || i + 2 + seglen > len) break;
        if (m == 0xC0 || m == 0xC1 || m == 0xC2) {
            h = (jpg[i + 5] << 8) | jpg[i + 6];
            w = (jpg[i + 7] << 8) | jpg[i + 8];
            break;
        }
        i += 2 + seglen;
    }
    if (w <= 20 || h <= 20) return false;

    lgfx::LGFX_Sprite sprite(&lcd);
    sprite.setColorDepth(16);
    sprite.setPsram(true);
    if (!sprite.createSprite(CAM_SIZE, CAM_SIZE)) return false;
    sprite.fillScreen(0x0000);
    // Scale so the shorter side fills the 240x240 square and crop the longer
    // side symmetrically (16:9 / 4:3 camera frame -> centered square).
    float zoom = (float)CAM_SIZE / (float)(w < h ? w : h);
    int offX = (int)lroundf((w * zoom - CAM_SIZE) * 0.5f);
    int offY = (int)lroundf((h * zoom - CAM_SIZE) * 0.5f);
    if (offX < 0) offX = 0;
    if (offY < 0) offY = 0;
    sprite.drawJpg(jpg, (uint32_t)len, 0, 0, CAM_SIZE, CAM_SIZE, offX, offY, zoom, zoom,
                   lgfx::datum_t::top_left);
    sprite.readRect(0, 0, CAM_SIZE, CAM_SIZE, (lgfx::rgb565_t *)dst);
    sprite.deleteSprite();
    return true;
}

bool ensureBuffers(int idx) {
    CamSlot &s = s_slots[idx];
    if (s.img[0] && s.img[1] && s.jpg && s.frame && s.dsc[0].data && s.dsc[1].data) return true;

    if (!s.img[0]) s.img[0] = (uint8_t *)ps_malloc(CAM_IMG_BYTES);
    if (!s.img[1]) s.img[1] = (uint8_t *)ps_malloc(CAM_IMG_BYTES);
    if (!s.jpg)    s.jpg    = (uint8_t *)ps_malloc(CAM_JPG_MAX);
    if (!s.frame)  s.frame  = (uint8_t *)ps_malloc(CAM_FRAME_MAX + 1);
    if (!s.img[0] || !s.img[1] || !s.jpg || !s.frame) {
        heap_caps_free(s.img[0]); heap_caps_free(s.img[1]);
        heap_caps_free(s.jpg);    heap_caps_free(s.frame);
        s.img[0] = s.img[1] = s.jpg = s.frame = nullptr;
        return false;
    }
    for (int k = 0; k < 2; k++) {
        memset(&s.dsc[k], 0, sizeof(s.dsc[k]));
        s.dsc[k].header.w  = CAM_SIZE;
        s.dsc[k].header.h  = CAM_SIZE;
        s.dsc[k].header.cf = LV_COLOR_FORMAT_RGB565;
        s.dsc[k].data_size = CAM_IMG_BYTES;
        s.dsc[k].data      = s.img[k];
    }
    log_i("Camera[%d]: buffers allocated (%u KB PSRAM)", idx,
          (unsigned)((2 * CAM_IMG_BYTES + CAM_JPG_MAX + CAM_FRAME_MAX + 1) / 1024));
    return true;
}

// ---------------------------------------------------------------- task

void camTask(void *) {
    uint32_t frameCount[MAX_PRINTERS] = {0};
    for (;;) {
        bool didWork = false;

        for (int i = 0; i < MAX_PRINTERS; i++) {
            CamSlot &slot = s_slots[i];

            if (s_busy) {
                if (slot.stream.open) {
                    slot.stream.close();
                    log_i("Camera[%d]: paused for thumbnail download", i);
                }
                continue;
            }

            char host[40], code[33];
            bool en = false;
            xSemaphoreTake(s_mutex, portMAX_DELAY);
            en = slot.enabled;
            if (en) {
                strlcpy(host, slot.host, sizeof(host));
                strlcpy(code, slot.code, sizeof(code));
            }
            xSemaphoreGive(s_mutex);

            if (!en) {
                if (slot.stream.open) {
                    slot.stream.close();
                    log_i("Camera[%d]: stream closed", i);
                }
                continue;
            }
            uint32_t now = millis();
            if ((int32_t)(now - slot.nextAttemptMs) < 0) continue;
            if ((int32_t)(now - slot.nextFrameMs) < 0) continue;

            if (!ensureBuffers(i)) {
                log_e("Camera[%d]: PSRAM allocation failed - camera disabled", i);
                slot.nextAttemptMs = now + 30000;
                continue;
            }
            didWork = true;

            if (!slot.stream.open || strcmp(slot.stream.host, host) != 0 || strcmp(slot.stream.code, code) != 0) {
                slot.stream.close();
                if (!streamOpen(slot.stream, host, code, i)) {
                    slot.stream.close();
                    // Back off: the printer's :6000 service refuses TLS sessions
                    // while its session table is full (e.g. after an unclean
                    // disconnect) - retry gently in the background.
                    slot.nextAttemptMs = millis() + 10000;
                    continue;
                }
            }

            size_t jpgLen = 0;
            xSemaphoreTake(s_jpg_mutex, portMAX_DELAY);
            jpgLen = camFetch(slot.stream, slot.frame, slot.jpg, CAM_JPG_MAX, i);
            slot.jpgLen = (uint32_t)jpgLen;
            xSemaphoreGive(s_jpg_mutex);
            if (jpgLen == 0) {
                slot.stream.close();
                slot.nextAttemptMs = millis() + 3000;
                continue;
            }

            xSemaphoreTake(s_mutex, portMAX_DELAY);
            uint8_t writeIdx = slot.hasFrame ? (uint8_t)(slot.activeImg ^ 1) : 0;
            xSemaphoreGive(s_mutex);

            uint32_t t0 = millis();
            if (!decodeJpeg(slot.jpg, jpgLen, slot.img[writeIdx])) {
                log_w("Camera[%d]: JPEG decode failed (%u bytes)", i, (unsigned)jpgLen);
                slot.nextFrameMs = millis() + 1000;
                continue;
            }

            uint32_t tNow = millis();
            uint32_t rev, wgen;
            xSemaphoreTake(s_mutex, portMAX_DELAY);
            slot.activeImg = writeIdx;
            slot.hasFrame  = true;
            rev = ++slot.rev;
            if (slot.webGen == 0 || (tNow - slot.webGenMs) >= CAM_WEB_GEN_MS) {
                slot.webGenMs = tNow;
                slot.webGen++;
            }
            wgen = slot.webGen;
            xSemaphoreGive(s_mutex);
            slot.nextFrameMs = tNow + CAM_INTERVAL_MS;

            frameCount[i]++;
            if (frameCount[i] <= 3 || (frameCount[i] % 20) == 1) {
                log_i("Camera[%d]: frame #%u ready (%u bytes JPEG, %u ms, rev %u, webgen %u)",
                      i, (unsigned)frameCount[i], (unsigned)jpgLen, (unsigned)(tNow - t0),
                      (unsigned)rev, (unsigned)wgen);
            }
            // Give the HTTP server / LVGL loop a chance between printers.
            break;  // continue with the next printer in the next iteration
        }

        vTaskDelay(pdMS_TO_TICKS(didWork ? 10 : 100));
    }
}

}  // namespace

// ---------------------------------------------------------------- public API

void cameraInit() {
    if (s_mutex) return;
    s_mutex     = xSemaphoreCreateMutex();
    s_jpg_mutex = xSemaphoreCreateMutex();
    if (!s_mutex || !s_jpg_mutex) return;
    if (xTaskCreatePinnedToCore(camTask, "camera", 16384, nullptr, 1, &s_task, 0) != pdPASS) {
        log_e("Camera: failed to start task");
        return;
    }
    log_i("Camera: task started (240x240 preview, %u KB PSRAM per active printer when used)",
          (unsigned)((2 * CAM_IMG_BYTES + CAM_JPG_MAX + CAM_FRAME_MAX + 1) / 1024));
}

void cameraService(int idx, bool active, const char *host, const char *accessCode) {
    if (!s_mutex || idx < 0 || idx >= MAX_PRINTERS) return;
    bool wants = active && host && host[0] && accessCode && accessCode[0];
    xSemaphoreTake(s_mutex, portMAX_DELAY);
    CamSlot &slot = s_slots[idx];
    if (wants) {
        if (!slot.enabled || strcmp(slot.host, host) != 0 || strcmp(slot.code, accessCode) != 0) {
            strlcpy(slot.host, host, sizeof(slot.host));
            strlcpy(slot.code, accessCode, sizeof(slot.code));
            slot.enabled = true;
        }
    } else if (slot.enabled) {
        slot.enabled = false;
    }
    xSemaphoreGive(s_mutex);
}

void cameraSetBusy(bool busy) {
    s_busy = busy;
}

uint32_t cameraRev(int idx) {
    if (idx < 0 || idx >= MAX_PRINTERS) return 0;
    return s_slots[idx].rev;
}

bool cameraHasFrame(int idx) {
    if (idx < 0 || idx >= MAX_PRINTERS) return false;
    return s_slots[idx].hasFrame;
}

uint32_t cameraWebGen(int idx) {
    if (idx < 0 || idx >= MAX_PRINTERS) return 0;
    return s_slots[idx].webGen;
}

const lv_img_dsc_t *cameraLockFrame(int idx) {
    if (!s_mutex || idx < 0 || idx >= MAX_PRINTERS) return nullptr;
    xSemaphoreTake(s_mutex, portMAX_DELAY);
    CamSlot &slot = s_slots[idx];
    if (!slot.hasFrame || !slot.img[slot.activeImg]) {
        xSemaphoreGive(s_mutex);
        return nullptr;
    }
    return &slot.dsc[slot.activeImg];
}

void cameraUnlockFrame() {
    if (s_mutex) xSemaphoreGive(s_mutex);
}

bool cameraLockJpeg(int idx, const uint8_t **data, uint32_t *len) {
    if (!s_jpg_mutex || idx < 0 || idx >= MAX_PRINTERS || !data || !len) return false;
    xSemaphoreTake(s_jpg_mutex, portMAX_DELAY);
    CamSlot &slot = s_slots[idx];
    if (!slot.jpg || slot.jpgLen == 0) {
        xSemaphoreGive(s_jpg_mutex);
        return false;
    }
    *data = slot.jpg;
    *len  = slot.jpgLen;
    return true;  // caller must call cameraUnlockJpeg()
}

void cameraUnlockJpeg() {
    if (s_jpg_mutex) xSemaphoreGive(s_jpg_mutex);
}
