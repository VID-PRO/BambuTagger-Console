#include "bambu_client.h"
#include "bambu_tls_client.h"
#include <Arduino.h>
#include <esp_heap_caps.h>
#include "mbedtls/version.h"

// URL-decode in-place: replaces %XX and + with the actual character
static void urlDecode(char *dst, const char *src, size_t dstLen) {
    size_t i = 0;
    while (*src && i + 1 < dstLen) {
        if (*src == '%' && src[1] && src[2]) {
            char hex[3] = { src[1], src[2], 0 };
            dst[i++] = (char)strtol(hex, nullptr, 16);
            src += 3;
        } else if (*src == '+') {
            dst[i++] = ' ';
            src++;
        } else {
            dst[i++] = *src++;
        }
    }
    dst[i] = '\0';
}

// Bambu printers don't always expose a plate_num field in MQTT status, but the
// on-printer gcode path (e.g. /data/Metadata/plate_3.gcode) and the job name
// (e.g. "wing_plate_3") encode the plate being printed as "plate_<N>".
// Scan for the number after the last "plate_" (case-insensitive) token.
static uint16_t parsePlateFrom(const char *s) {
    if (!s) return 0;
    const char *best = nullptr;
    for (const char *p = s; *p; p++) {
        // case-insensitive match of "plate"
        if ((*p=='p'||*p=='P') && (p[1]=='l'||p[1]=='L') &&
            (p[2]=='a'||p[2]=='A') && (p[3]=='t'||p[3]=='T') &&
            (p[4]=='e'||p[4]=='E') && p[5] == '_') {
            best = p + 6;
        }
    }
    if (!best) return 0;
    uint32_t n = 0;
    while (*best >= '0' && *best <= '9') {
        n = n * 10 + (uint32_t)(*best - '0');
        if (n > 65535) break;
        best++;
    }
    return (n > 0 && n <= 65535) ? (uint16_t)n : 0;
}

BambuClient::BambuClient() {}

// ─────────────────────────────────────────────────────────────
void BambuClient::begin(const char *ip, const char *serial, const char *access_code) {
    strncpy(_ip,     ip,           sizeof(_ip)     - 1);
    strncpy(_serial, serial,       sizeof(_serial) - 1);
    strncpy(_code,   access_code,  sizeof(_code)   - 1);
    strncpy(_status.ip, ip, sizeof(_status.ip) - 1);

    snprintf(_sub_topic, sizeof(_sub_topic), "device/%s/report",  _serial);
    snprintf(_pub_topic, sizeof(_pub_topic), "device/%s/request", _serial);

    _mqtt.setServer(_ip, 8883);
    _mqtt.setBufferSize(32768);  // Bambu pushall can exceed 15 KB with AMS data
    _mqtt.setCallback([this](char *topic, uint8_t *payload, unsigned int len) {
        _onMessage(topic, payload, len);
    });

    log_i("BambuClient configured for %s @ %s", _serial, _ip);
}

// ─────────────────────────────────────────────────────────────
void BambuClient::loop() {
    unsigned long now = millis();

    // PubSubClient::loop() is the only place that reads incoming messages
    // AND maintains the keep-alive ping, so it must run regularly whenever
    // the underlying TLS socket is alive (or raw data is waiting).
    // Previously it was throttled to every ~10s and gated on
    // _mqtt.connected()/freshness — that starved the keep-alive and never
    // flushed the initial SUBSCRIBE + pushall, leaving the link idle
    // (MQTT dot stuck red, no status ever shown).  Gating loop() on the real
    // socket state (instead of calling it unconditionally) still avoids the
    // noisy "Unexpected: RES: 0" logs that dead sockets produce.
    bool tls_alive = _tls && _tls->connected();
    bool has_data  = _tls && _tls->available() > 0;
    if (has_data || (tls_alive && now - _last_loop >= 20UL)) {
        _last_loop = now;
        _mqtt.loop();
    }

    bool is_fresh = (now - _last_data_time < 60000UL);

    // Reconnect when PubSubClient admits the connection is gone AND
    // data is stale (or was never received).  Without the freshness
    // guard a false-negative _mqtt.connected() would trigger needless
    // reconnects while data is still flowing.
    if (!_mqtt.connected() && (!_has_received_data || !is_fresh)) {
        if (now - _last_connect_attempt >= RECONNECT_INTERVAL) {
            _last_connect_attempt = now;
            _connect();
        }
    }
}

// ─────────────────────────────────────────────────────────────
bool BambuClient::isConnected() {
    return (_tls && (_tls->connected() || _tls->available() > 0))
        || _mqtt.connected();
}

bool BambuClient::isConnectedOrFresh(unsigned long graceMs) {
    // PubSubClient::connected() can false-negative on ESP32 WiFiClientSecure.
    // We self-report "connected" when:
    //   1. PubSubClient says connected, OR
    //   2. The raw TLS client has data waiting, OR
    //   3. Data was received within the grace window (bypasses connected() bug).
    if (!_has_received_data) return false;
    return _mqtt.connected()
        || (_tls && _tls->available() > 0)
        || (millis() - _last_data_time < graceMs);
}

// ─────────────────────────────────────────────────────────────
void BambuClient::requestFullUpdate() {
    if (!_mqtt.connected()) return;
    // Bambu "get_version" + "pushing_all" request
    static const char *req =
        "{\"pushing\":{\"sequence_id\":\"0\",\"command\":\"pushall\"}}";
    _mqtt.publish(_pub_topic, req);
}

// ─────────────────────────────────────────────────────────────
void BambuClient::sendCommand(const char *json) {
    if (!_mqtt.connected()) return;
    _mqtt.publish(_pub_topic, json);
}

void BambuClient::pause() {
    sendCommand("{\"print\":{\"sequence_id\":\"0\",\"command\":\"pause\"}}");
}

void BambuClient::resume() {
    sendCommand("{\"print\":{\"sequence_id\":\"0\",\"command\":\"resume\"}}");
}

void BambuClient::stop() {
    sendCommand("{\"print\":{\"sequence_id\":\"0\",\"command\":\"stop\"}}");
}

// ─────────────────────────────────────────────────────────────
void BambuClient::_connect() {
    log_i("MQTT connect attempt: freeHeap=%u internal=%u psram=%u",
          (unsigned)ESP.getFreeHeap(),
          (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
          (unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM));

    // TEMP DIAG: throwaway raw-mbedTLS probe to dump the server's TLS reply
    {
        BambuTlsClient probe;
        bool ok = probe.connect(_ip, 8883, nullptr, 5000);
        log_i("DIAG probe TLS connect: %s", ok ? "OK" : "FAIL");
        probe.stop();

        // Enumerate which cipher suites the runtime mbedTLS actually knows.
        const int *all = mbedtls_ssl_list_ciphersuites();
        int count = 0;
        log_i("DIAG mbedtls_ssl_list_ciphersuites() = %p", (const void*)all);
        if (all) {
            for (; all[count] != 0; count++) {
                if (count < 16) log_i("DIAG suite[%d] = 0x%04X", count, all[count]);
            }
            log_i("DIAG total suites = %d", count);
        }
        // Compare compile-time vs runtime mbedTLS versions to detect ABI mismatch.
        const char *hdr = MBEDTLS_VERSION_STRING;
        char rt[32] = {0};
        mbedtls_version_get_string_full(rt);
        log_i("DIAG mbedTLS hdr=%s rt=%s sizeof(ssl_config)=%u sizeof(ssl_context)=%u",
              hdr, rt, (unsigned)sizeof(mbedtls_ssl_config), (unsigned)sizeof(mbedtls_ssl_context));
    }

    if (_tls) {
        _tls->stop();
        // Drain any residual data before closing so the TCP stack doesn't
        // leave stale bytes that interfere with the next connection.
        while (_tls->available() > 0) { uint8_t tmp[64]; _tls->read(tmp, 64); }
        delete _tls;
    }
    _tls = new WiFiClientSecure();
    _tls->setInsecure();     // Bambu uses a self-signed certificate
    _tls->setTimeout(10);    // seconds
    _mqtt.setClient(*_tls);

    // Unique client ID
    char cid[24];
    snprintf(cid, sizeof(cid), "bambu_esp_%06lX", (unsigned long)(ESP.getEfuseMac() & 0xFFFFFF));

    if (_mqtt.connect(cid, "bblp", _code)) {
        // log_i("MQTT connected");
        _mqtt.subscribe(_sub_topic);
        requestFullUpdate();
    } else {
        log_w("MQTT connect failed, rc=%d (freeHeap=%u internal=%u psram=%u)",
              _mqtt.state(),
              (unsigned)ESP.getFreeHeap(),
              (unsigned)heap_caps_get_free_size(MALLOC_CAP_INTERNAL),
              (unsigned)heap_caps_get_free_size(MALLOC_CAP_SPIRAM));
    }
}

// ─────────────────────────────────────────────────────────────
void BambuClient::_onMessage(const char *topic, uint8_t *payload, unsigned int len) {
    // log_i("MQTT msg: topic=%s len=%u", topic, len);
    _last_data_time = millis();
    _has_received_data = true;

    // Parse JSON
    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, payload, len);
    if (err) {
        log_w("JSON parse error: %s (len=%u)", err.c_str(), len);
        return;
    }
    _parse(doc);
}

// ─────────────────────────────────────────────────────────────
void BambuClient::_parse(JsonDocument &doc) {
    JsonObject print = doc["print"];
    if (print.isNull()) return;  // Could be "system" or "info" message

    const char *cmd = print["command"] | "";
    // log_d("print command: \"%s\"", cmd);
    // Accept push_status, pushall, project_file, and empty-command messages.
    // Skip only unknown non-empty commands (e.g. "ams_filament_setting").
    if (strlen(cmd) > 0
        && strcmp(cmd, "push_status")   != 0
        && strcmp(cmd, "pushall")       != 0
        && strcmp(cmd, "project_file")  != 0
        && strcmp(cmd, "gcode_line")    != 0) {
        // log_d("skipping command: %s", cmd);
        return;
    }

    // ── State ────────────────────────────────────────────────
    const char *gs = print["gcode_state"] | "";
    if (strlen(gs) > 0) {
        strncpy(_status.state_str, gs, sizeof(_status.state_str) - 1);
        _status.state = _stateFromString(gs);
    }

    // ── Job info ─────────────────────────────────────────────
    const char *jn = print["subtask_name"] | "";
    if (strlen(jn) > 0 && strcmp(jn, _last_job_name) != 0) {
        urlDecode(_status.job_name, jn, sizeof(_status.job_name));
        strncpy(_last_job_name, jn, sizeof(_last_job_name) - 1);
        _status.fresh_thumb = true;  // signal: fetch new thumbnail
    }
    const char *pid = print["project_id"] | "";
    if (strlen(pid) > 0) strncpy(_status.project_id, pid, sizeof(_status.project_id) - 1);

    // gcode_file gives the actual on-printer path, e.g. /sdcard/cache/foo.3mf
    const char *gf = print["gcode_file"] | "";
    if (strlen(gf) > 0) {
        strncpy(_status.gcode_file, gf, sizeof(_status.gcode_file) - 1);
        // log_i("gcode_file: %s", gf);
    }

    // ── Progress ─────────────────────────────────────────────
    if (!print["mc_percent"].isNull())
        _status.progress = (uint8_t)print["mc_percent"].as<int>();

    if (!print["mc_remaining_time"].isNull())
        _status.remaining_min = (uint16_t)print["mc_remaining_time"].as<int>();

    if (!print["layer_num"].isNull())
        _status.layer_cur   = (uint16_t)print["layer_num"].as<int>();

    if (!print["total_layer_num"].isNull())
        _status.layer_total = (uint16_t)print["total_layer_num"].as<int>();

    // Plate number (1-based). Bambu printers may expose it directly as
    // plate_num, but more often it's only encoded in the gcode path / job
    // name as "plate_<N>". Resolve in that order, then re-trigger a thumb
    // fetch if the plate changes within the same job.
    {
        uint16_t pn = 0;
        if (!print["plate_num"].isNull()) {
            pn = (uint16_t)print["plate_num"].as<int>();
        } else {
            pn = parsePlateFrom(gf);
            if (pn == 0) pn = parsePlateFrom(jn);   // job name fallback
        }
        if (pn > 0 && pn != _status.plate_num) {
            _status.plate_num = pn;
            if (strlen(_status.job_name) > 0) {
                log_i("plate -> %u (mqtt=%d gcode='%s')", pn,
                      print["plate_num"].isNull() ? -1 : print["plate_num"].as<int>(),
                      gf ? gf : "");
                _status.fresh_thumb = true;
            }
        }
    }

    // ── Temperatures ─────────────────────────────────────────
    if (!print["nozzle_temper"].isNull())
        _status.temp_nozzle   = print["nozzle_temper"].as<float>();

    if (!print["nozzle_target_temper"].isNull())
        _status.temp_nozzle_t = print["nozzle_target_temper"].as<float>();

    if (!print["bed_temper"].isNull())
        _status.temp_bed      = print["bed_temper"].as<float>();

    if (!print["bed_target_temper"].isNull())
        _status.temp_bed_t    = print["bed_target_temper"].as<float>();

    if (!print["chamber_temper"].isNull())
        _status.temp_chamber  = print["chamber_temper"].as<float>();

    // ── Misc ─────────────────────────────────────────────────
    if (!print["spd_mag"].isNull())
        _status.speed_pct = (uint8_t)print["spd_mag"].as<int>();

    const char *sig = print["wifi_signal"] | "";
    if (strlen(sig) > 0) strncpy(_status.wifi_signal, sig, sizeof(_status.wifi_signal) - 1);

    _status.sd_present = print["sdcard"] | false;

    // Fire callback
    if (_cb) _cb(_status);
}

// ─────────────────────────────────────────────────────────────
PrintState BambuClient::_stateFromString(const char *s) {
    if (strcmp(s, "IDLE")    == 0) return PrintState::IDLE;
    if (strcmp(s, "RUNNING") == 0) return PrintState::RUNNING;
    if (strcmp(s, "PAUSE")   == 0) return PrintState::PAUSE;
    if (strcmp(s, "FINISH")  == 0) return PrintState::FINISH;
    if (strcmp(s, "FAILED")  == 0) return PrintState::FAILED;
    if (strcmp(s, "PREPARE") == 0) return PrintState::PREPARE;
    return PrintState::UNKNOWN;
}
