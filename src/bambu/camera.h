#pragma once
/**
 * camera.h — Live camera stills from the Bambu Lab printer's LAN
 * "Printer Preview" service (TLS port 6000, JPEG frame of `mem:/26`,
 * the same source Bambu Studio / BambuTagger-Knomi use).
 *
 * The camera task keeps one TLS session per enabled printer, downloads the
 * latest chamber-camera JPEG, decodes it with LovyanGFX into a 240x240 RGB565
 * PSRAM buffer (center-cropped, double buffered) and publishes it through a
 * revision counter. The status/overview screens and the web dashboard
 * alternate every 5 s between this camera still and the FTPS print thumbnail.
 *
 * If the printer does not expose port 6000 (e.g. LAN-only liveview disabled),
 * no frame is ever published and the UI keeps showing the thumbnail.
 */
#include <lvgl.h>
#include <stdint.h>
#include <stdbool.h>

/** Create mutexes and spawn the camera task (Core 0). Call once in setup(). */
void cameraInit();

/** Enable/disable camera fetching for printer `idx`. Cheap to call periodically. */
void cameraService(int idx, bool active, const char *host, const char *accessCode);

/** Pause camera streams while the thumbnail (FTPS/ZIP scan) is downloading;
 *  avoids overloading the printer's preview service and WiFi link. */
void cameraSetBusy(bool busy);

/** Revision counter of the latest published frame (0 = no frame yet). */
uint32_t cameraRev(int idx);
/** True once at least one frame has been decoded for this printer. */
bool cameraHasFrame(int idx);
/** Snapshot generation for the web dashboard, advanced every 5 s while frames arrive. */
uint32_t cameraWebGen(int idx);

/** Lock the latest decoded frame and return its descriptor (nullptr when none). */
const lv_img_dsc_t *cameraLockFrame(int idx);
void cameraUnlockFrame();

/** Lock the latest raw camera JPEG for streaming; caller must call cameraUnlockJpeg(). */
bool cameraLockJpeg(int idx, const uint8_t **data, uint32_t *len);
void cameraUnlockJpeg();
