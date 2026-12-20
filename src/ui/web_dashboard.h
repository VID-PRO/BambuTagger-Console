#pragma once

#include <stddef.h>
#include <stdint.h>

#define WEB_DASHBOARD_MAX_PRINTERS 4
#define WEB_THUMB_MAX_SIZE (32 * 1024)

struct WebPrinterStatus {
    char name[32]      = {};
    char state[16]     = {};
    char job_name[64]  = {};
    uint8_t progress   = 0;
    int  remaining_min = 0;
    float temp_nozzle   = 0.f;
    float temp_nozzle_t = 0.f;
    float temp_bed      = 0.f;
    float temp_bed_t    = 0.f;
    float temp_chamber  = 0.f;
    int  layer_cur     = 0;
    int  layer_total   = 0;
    int  plate_num     = 1;   // currently-printing plate (1-based)
    uint8_t speed_pct  = 100;
    int  wifi_signal   = 0;
    bool sd_present    = false;
    bool has_thumb     = false;
    uint8_t thumb_gen  = 0;
};

extern WebPrinterStatus g_web_status[WEB_DASHBOARD_MAX_PRINTERS];
extern int              g_web_printer_count;
extern uint8_t         *g_web_thumb_buf[WEB_DASHBOARD_MAX_PRINTERS];
extern size_t           g_web_thumb_sz[WEB_DASHBOARD_MAX_PRINTERS];
