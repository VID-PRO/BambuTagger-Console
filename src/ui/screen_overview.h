#pragma once
/**
 * screen_overview.h — SpoolBuddy-style printer grid overview
 *
 * Shows all configured printers as dark cards inside the 800x348 content slot:
 *   1 printer  → single large card
 *   2 printers → two large cards side by side
 *   3-4        → 2×2 grid of compact cards
 *
 * Tap a card → show full-screen detail for that printer.
 */
#include <lvgl.h>
#include <functional>
#include "../bambu/bambu_client.h"
#include "../config.h"

class ScreenOverview {
public:
    void create(lv_obj_t *parent);

    /** Set number of printers and rebuild layout. */
    void setNumPrinters(int n);

    /** Update a specific card with live status. */
    void updateCard(int idx, const PrinterStatus &s);

    /** Push a decoded thumbnail to a card. */
    void setThumbnail(int idx, const lv_img_dsc_t *dsc);

    /** Hide the thumbnail and show the placeholder again. */
    void clearThumbnail(int idx);

    /** Register tap callback (passes printer index). */
    void onPrinterTap(std::function<void(int)> cb) { _tap_cb = cb; }

    lv_obj_t *root() const { return _root; }

private:
    struct Card {
        lv_obj_t *root         = nullptr;
        lv_obj_t *dot          = nullptr;
        lv_obj_t *lbl_name     = nullptr;
        lv_obj_t *lbl_state    = nullptr;
        lv_obj_t *lbl_job      = nullptr;
        lv_obj_t *thumb_box    = nullptr;
        lv_obj_t *img_thumb    = nullptr;
        lv_obj_t *thumb_ph     = nullptr;
        lv_obj_t *info_large   = nullptr;
        lv_obj_t *info_compact = nullptr;

        // Large-card detail values (single column, 6 rows)
        lv_obj_t *lg_nozzle    = nullptr;
        lv_obj_t *lg_bed       = nullptr;
        lv_obj_t *lg_chamber   = nullptr;
        lv_obj_t *lg_layers    = nullptr;
        lv_obj_t *lg_remain    = nullptr;
        lv_obj_t *lg_speed     = nullptr;

        // Compact-card detail values (2 columns × 3 rows)
        lv_obj_t *sm_nozzle    = nullptr;
        lv_obj_t *sm_bed       = nullptr;
        lv_obj_t *sm_chamber   = nullptr;
        lv_obj_t *sm_layers    = nullptr;
        lv_obj_t *sm_speed     = nullptr;
        lv_obj_t *sm_remain    = nullptr;

        lv_obj_t *bar_prog     = nullptr;
        lv_obj_t *lbl_prog     = nullptr;

        uint8_t   *thumb_buf   = nullptr;
        lv_img_dsc_t thumb_dsc = {};
        int        thumb_size  = 0;
        bool       compact     = false;
    } _cards[MAX_PRINTERS];

    lv_obj_t *_root       = nullptr;
    lv_obj_t *_lbl_empty  = nullptr;
    int       _num_printers = 0;
    std::function<void(int)> _tap_cb;

    void _createCard(int idx);
    void _layoutCard(int idx, int cw, int ch, bool compact);
    void _buildLayout();
    static void _card_static_cb(lv_event_t *e);
};
