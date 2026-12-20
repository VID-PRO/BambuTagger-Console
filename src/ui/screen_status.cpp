#include "screen_status.h"
#include "config.h"
#include "ui_theme.h"
#include <stdio.h>
#include <string.h>
#include <esp_heap_caps.h>

static const int THUMB_DISP = 168;

static void _transparent(lv_obj_t *obj) {
    lv_obj_set_style_bg_opa(obj, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(obj, 0, 0);
    lv_obj_set_style_radius(obj, 0, 0);
    lv_obj_set_style_shadow_width(obj, 0, 0);
    lv_obj_set_style_pad_all(obj, 0, 0);
    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(obj, LV_OBJ_FLAG_CLICKABLE);
}

static lv_obj_t *_make_pair_row(lv_obj_t *parent,
                                const char *cap1, lv_obj_t **val1,
                                const char *cap2, lv_obj_t **val2) {
    lv_obj_t *row = lv_obj_create(parent);
    _transparent(row);
    lv_obj_set_width(row, lv_pct(100));
    lv_obj_set_height(row, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(row, 18, 0);

    auto makeCol = [&](const char *cap, lv_obj_t **out) {
        lv_obj_t *col = lv_obj_create(row);
        _transparent(col);
        lv_obj_set_width(col, 0);
        lv_obj_set_flex_grow(col, 1);
        lv_obj_set_height(col, LV_SIZE_CONTENT);
        lv_obj_set_flex_flow(col, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(col, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

        lv_obj_t *cl = lv_label_create(col);
        lv_label_set_text(cl, cap);
        lv_obj_set_style_text_font(cl, &lv_font_montserrat_12, 0);
        lv_obj_set_style_text_color(cl, UI_COLOR_MUTED, 0);
        lv_obj_set_width(cl, 82);

        lv_obj_t *vl = lv_label_create(col);
        lv_label_set_text(vl, "-");
        lv_obj_set_style_text_font(vl, &lv_font_montserrat_16, 0);
        lv_obj_set_style_text_color(vl, UI_COLOR_TEXT, 0);
        lv_obj_set_style_text_align(vl, LV_TEXT_ALIGN_RIGHT, 0);
        lv_label_set_long_mode(vl, LV_LABEL_LONG_DOT);
        lv_obj_set_width(vl, 0);
        lv_obj_set_flex_grow(vl, 1);
        *out = vl;
    };

    makeCol(cap1, val1);
    makeCol(cap2, val2);
    return row;
}

static lv_obj_t *_make_full_row(lv_obj_t *parent, const char *cap, lv_obj_t **val_out) {
    lv_obj_t *row = lv_obj_create(parent);
    _transparent(row);
    lv_obj_set_width(row, lv_pct(100));
    lv_obj_set_height(row, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);

    lv_obj_t *cl = lv_label_create(row);
    lv_label_set_text(cl, cap);
    lv_obj_set_style_text_font(cl, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(cl, UI_COLOR_MUTED, 0);
    lv_obj_set_width(cl, 82);

    lv_obj_t *vl = lv_label_create(row);
    lv_label_set_text(vl, "-");
    lv_obj_set_style_text_font(vl, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_color(vl, UI_COLOR_TEXT, 0);
    lv_obj_set_style_text_align(vl, LV_TEXT_ALIGN_RIGHT, 0);
    lv_label_set_long_mode(vl, LV_LABEL_LONG_DOT);
    lv_obj_set_width(vl, 0);
    lv_obj_set_flex_grow(vl, 1);
    *val_out = vl;
    return row;
}

// ─────────────────────────────────────────────────────────────
void ScreenStatus::create(lv_obj_t *parent) {
    // Root fills the content container
    _root = lv_obj_create(parent);
    lv_obj_set_size(_root, UI_CONTENT_W, UI_CONTENT_H);
    lv_obj_align(_root, LV_ALIGN_TOP_LEFT, 0, 0);
    lv_obj_set_style_bg_color(_root, UI_COLOR_BG, 0);
    lv_obj_set_style_bg_opa(_root, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(_root, 0, 0);
    lv_obj_set_style_pad_all(_root, 0, 0);
    lv_obj_set_style_radius(_root, 0, 0);
    lv_obj_clear_flag(_root, LV_OBJ_FLAG_SCROLLABLE);

    // ── Title bar (28 px) with optional back button ───────────
    lv_obj_t *bar = lv_obj_create(_root);
    lv_obj_set_size(bar, UI_CONTENT_W, 28);
    lv_obj_set_pos(bar, 0, 0);
    lv_obj_set_style_bg_color(bar, UI_COLOR_BAR, 0);
    lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(bar, 0, 0);
    lv_obj_set_style_radius(bar, 0, 0);
    lv_obj_set_style_pad_all(bar, 0, 0);
    lv_obj_clear_flag(bar, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(bar, LV_OBJ_FLAG_CLICKABLE);

    lv_obj_t *title = lv_label_create(bar);
    lv_label_set_text(title, "Printer");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(title, UI_COLOR_ACCENT, 0);
    lv_obj_set_style_text_align(title, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_size(title, UI_CONTENT_W, 28);
    lv_obj_center(title);

    _btn_back = lv_btn_create(bar);
    lv_obj_set_size(_btn_back, 40, 28);
    lv_obj_set_pos(_btn_back, 0, 0);
    lv_obj_set_style_bg_opa(_btn_back, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(_btn_back, 0, 0);
    lv_obj_set_style_radius(_btn_back, 0, 0);
    lv_obj_set_style_shadow_width(_btn_back, 0, 0);
    lv_obj_set_style_pad_all(_btn_back, 0, 0);
    lv_obj_clear_flag(_btn_back, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(_btn_back, _back_btn_cb, LV_EVENT_CLICKED, this);
    lv_obj_add_flag(_btn_back, LV_OBJ_FLAG_HIDDEN);

    lv_obj_t *back_lbl = lv_label_create(_btn_back);
    lv_label_set_text(back_lbl, LV_SYMBOL_PREV);
    lv_obj_set_style_text_font(back_lbl, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(back_lbl, UI_COLOR_ACCENT, 0);
    lv_obj_center(back_lbl);

    // ── Printer status row ────────────────────────────────────
    _dot = lv_obj_create(_root);
    lv_obj_set_size(_dot, 10, 10);
    lv_obj_set_pos(_dot, 12, 43);
    lv_obj_set_style_radius(_dot, 5, 0);
    lv_obj_set_style_bg_color(_dot, UI_COLOR_DIM, 0);
    lv_obj_set_style_bg_opa(_dot, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(_dot, 0, 0);
    lv_obj_set_style_pad_all(_dot, 0, 0);
    lv_obj_clear_flag(_dot, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(_dot, LV_OBJ_FLAG_CLICKABLE);

    _lbl_printer = lv_label_create(_root);
    lv_label_set_text(_lbl_printer, "");
    lv_obj_set_style_text_font(_lbl_printer, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(_lbl_printer, UI_COLOR_TEXT, 0);
    lv_obj_set_pos(_lbl_printer, 28, 34);
    lv_obj_set_width(_lbl_printer, 396);
    lv_label_set_long_mode(_lbl_printer, LV_LABEL_LONG_DOT);

    _lbl_state = lv_label_create(_root);
    lv_label_set_text(_lbl_state, "IDLE");
    lv_obj_set_style_text_font(_lbl_state, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_color(_lbl_state, UI_COLOR_MUTED, 0);
    lv_obj_set_style_text_align(_lbl_state, LV_TEXT_ALIGN_RIGHT, 0);
    lv_obj_set_pos(_lbl_state, 432, 38);
    lv_obj_set_width(_lbl_state, 160);

    // ── Progress bar ──────────────────────────────────────────
    _bar_prog = lv_bar_create(_root);
    lv_obj_set_pos(_bar_prog, 12, 74);
    lv_obj_set_size(_bar_prog, 580, 8);
    lv_bar_set_range(_bar_prog, 0, 100);
    lv_bar_set_value(_bar_prog, 0, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(_bar_prog, UI_COLOR_BORDER, 0);
    lv_obj_set_style_bg_opa(_bar_prog, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(_bar_prog, UI_COLOR_ACCENT, LV_PART_INDICATOR);
    lv_obj_set_style_bg_opa(_bar_prog, LV_OPA_COVER, LV_PART_INDICATOR);
    lv_obj_set_style_radius(_bar_prog, 4, 0);
    lv_obj_set_style_radius(_bar_prog, 4, LV_PART_INDICATOR);
    lv_obj_clear_flag(_bar_prog, LV_OBJ_FLAG_CLICKABLE);

    // ── Detail rows (left) ────────────────────────────────────
    lv_obj_t *info = lv_obj_create(_root);
    _transparent(info);
    lv_obj_set_pos(info, 12, 98);
    lv_obj_set_size(info, 580, 165);
    lv_obj_set_flex_flow(info, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(info, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_style_pad_row(info, 6, 0);

    _make_pair_row(info, "Nozzle",   &_lbl_nozzle,  "Bed",       &_lbl_bed);
    _make_pair_row(info, "Progress", &_lbl_prog,    "Remaining", &_lbl_time);
    _make_pair_row(info, "Chamber",  &_lbl_chamber, "Layers",    &_lbl_layer);
    _make_pair_row(info, "Speed",    &_lbl_speed,   "Plate",     &_lbl_plate);
    _make_full_row(info, "Job",      &_lbl_job);

    // ── Preview card (right) ──────────────────────────────────
    _preview_card = lv_obj_create(_root);
    lv_obj_set_pos(_preview_card, 604, 70);
    lv_obj_set_size(_preview_card, 184, 184);
    ui_style_card(_preview_card, 8);
    lv_obj_clear_flag(_preview_card, LV_OBJ_FLAG_CLICKABLE);

    _thumb_ph = lv_label_create(_preview_card);
    lv_label_set_text(_thumb_ph, LV_SYMBOL_IMAGE);
    lv_obj_set_style_text_font(_thumb_ph, &lv_font_montserrat_36, 0);
    lv_obj_set_style_text_color(_thumb_ph, UI_COLOR_DIM, 0);
    lv_obj_center(_thumb_ph);

    _img_thumb = lv_img_create(_preview_card);
    lv_obj_set_size(_img_thumb, THUMB_DISP, THUMB_DISP);
    lv_obj_set_style_radius(_img_thumb, 6, 0);
    lv_obj_set_style_clip_corner(_img_thumb, true, 0);
    lv_obj_add_flag(_img_thumb, LV_OBJ_FLAG_HIDDEN);

    // ── Control buttons (bottom row) ──────────────────────────
    _btn_pause = lv_btn_create(_root);
    lv_obj_set_pos(_btn_pause, 12, 300);
    lv_obj_set_size(_btn_pause, 168, 40);
    ui_style_accent_btn(_btn_pause);
    lv_obj_add_event_cb(_btn_pause, _pause_btn_cb, LV_EVENT_CLICKED, this);
    lv_obj_add_flag(_btn_pause, LV_OBJ_FLAG_HIDDEN);

    _lbl_pause_btn = lv_label_create(_btn_pause);
    lv_label_set_text(_lbl_pause_btn, LV_SYMBOL_PAUSE "  Pause");
    lv_obj_set_style_text_font(_lbl_pause_btn, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_color(_lbl_pause_btn, lv_color_white(), 0);
    lv_obj_center(_lbl_pause_btn);

    _btn_stop = lv_btn_create(_root);
    lv_obj_set_pos(_btn_stop, 190, 300);
    lv_obj_set_size(_btn_stop, 148, 40);
    lv_obj_set_style_bg_color(_btn_stop, UI_COLOR_RED_BG, 0);
    lv_obj_set_style_bg_opa(_btn_stop, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(_btn_stop, UI_COLOR_RED, 0);
    lv_obj_set_style_border_width(_btn_stop, 1, 0);
    lv_obj_set_style_radius(_btn_stop, 6, 0);
    lv_obj_set_style_shadow_width(_btn_stop, 0, 0);
    lv_obj_set_style_pad_all(_btn_stop, 0, 0);
    lv_obj_clear_flag(_btn_stop, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(_btn_stop, _stop_btn_cb, LV_EVENT_CLICKED, this);
    lv_obj_add_flag(_btn_stop, LV_OBJ_FLAG_HIDDEN);

    lv_obj_t *stop_lbl = lv_label_create(_btn_stop);
    lv_label_set_text(stop_lbl, LV_SYMBOL_STOP "  Stop Print");
    lv_obj_set_style_text_font(stop_lbl, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_color(stop_lbl, UI_COLOR_RED_SOFT, 0);
    lv_obj_center(stop_lbl);

    // ── No-connection overlay ─────────────────────────────────
    _lbl_noconn = lv_label_create(_root);
    lv_obj_set_style_text_font(_lbl_noconn, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_color(_lbl_noconn, UI_COLOR_AMBER, 0);
    lv_obj_set_style_bg_color(_lbl_noconn, UI_COLOR_BAR, 0);
    lv_obj_set_style_bg_opa(_lbl_noconn, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(_lbl_noconn, UI_COLOR_BORDER, 0);
    lv_obj_set_style_border_width(_lbl_noconn, 1, 0);
    lv_obj_set_style_radius(_lbl_noconn, 6, 0);
    lv_obj_set_style_pad_hor(_lbl_noconn, 14, 0);
    lv_obj_set_style_pad_ver(_lbl_noconn, 8, 0);
    lv_label_set_text(_lbl_noconn, LV_SYMBOL_WARNING "  Connecting to printer...");
    lv_obj_align(_lbl_noconn, LV_ALIGN_CENTER, 0, 14);
    lv_obj_add_flag(_lbl_noconn, LV_OBJ_FLAG_HIDDEN);
}

// ─────────────────────────────────────────────────────────────
void ScreenStatus::update(const PrinterStatus &s) {
    if (_show_back && _btn_back) lv_obj_clear_flag(_btn_back, LV_OBJ_FLAG_HIDDEN);
    else if (_btn_back)          lv_obj_add_flag(_btn_back, LV_OBJ_FLAG_HIDDEN);

    if (strlen(s.name) > 0) setPrinterName(s.name);

    lv_obj_add_flag(_lbl_noconn, LV_OBJ_FLAG_HIDDEN);

    if (strlen(s.job_name) > 0) {
        lv_label_set_text(_lbl_job, s.job_name);
        lv_obj_set_style_text_color(_lbl_job, UI_COLOR_TEXT, 0);
    } else {
        lv_label_set_text(_lbl_job, "No active print");
        lv_obj_set_style_text_color(_lbl_job, UI_COLOR_MUTED, 0);
    }

    lv_label_set_text(_lbl_state, s.state_str[0] ? s.state_str : "IDLE");
    lv_color_t sc = ui_state_color(s.state);
    lv_obj_set_style_text_color(_lbl_state, sc, 0);
    lv_obj_set_style_bg_color(_dot, sc, 0);
    lv_obj_set_style_bg_color(_bar_prog, sc, LV_PART_INDICATOR);

    lv_bar_set_value(_bar_prog, s.progress, LV_ANIM_ON);
    char buf[64];

    snprintf(buf, sizeof(buf), "%u%%", s.progress);
    lv_label_set_text(_lbl_prog, buf);

    if (s.temp_nozzle_t > 0.5f)
        snprintf(buf, sizeof(buf), "%.0f°C / %.0f°C", s.temp_nozzle, s.temp_nozzle_t);
    else
        snprintf(buf, sizeof(buf), "%.0f°C", s.temp_nozzle);
    lv_label_set_text(_lbl_nozzle, buf);

    if (s.temp_bed_t > 0.5f)
        snprintf(buf, sizeof(buf), "%.0f°C / %.0f°C", s.temp_bed, s.temp_bed_t);
    else
        snprintf(buf, sizeof(buf), "%.0f°C", s.temp_bed);
    lv_label_set_text(_lbl_bed, buf);

    snprintf(buf, sizeof(buf), "%.0f°C", s.temp_chamber);
    lv_label_set_text(_lbl_chamber, buf);

    snprintf(buf, sizeof(buf), "%u / %u", s.layer_cur, s.layer_total);
    lv_label_set_text(_lbl_layer, buf);

    uint16_t h = s.remaining_min / 60;
    uint16_t m = s.remaining_min % 60;
    if (h > 0) snprintf(buf, sizeof(buf), "%uh %02um", h, m);
    else       snprintf(buf, sizeof(buf), "%um", m);
    lv_label_set_text(_lbl_time, buf);

    snprintf(buf, sizeof(buf), "%u%%", s.speed_pct);
    lv_label_set_text(_lbl_speed, buf);

    snprintf(buf, sizeof(buf), "%u", s.plate_num ? s.plate_num : 1);
    lv_label_set_text(_lbl_plate, buf);

    _updateControls(s.state);
}

// ─────────────────────────────────────────────────────────────
void ScreenStatus::setThumbnail(const lv_img_dsc_t *img_dsc) {
    if (!img_dsc) return;
    int sw = img_dsc->header.w, sh = img_dsc->header.h;
    if (sw <= 0 || sh <= 0) return;

    if (!_thumb_buf) {
        _thumb_buf = (uint8_t *)heap_caps_malloc(THUMB_DISP * THUMB_DISP * 2, MALLOC_CAP_SPIRAM);
        if (!_thumb_buf) return;
        _thumb_size = THUMB_DISP;
        _thumb_dsc.header.w  = THUMB_DISP;
        _thumb_dsc.header.h  = THUMB_DISP;
        _thumb_dsc.header.cf = LV_COLOR_FORMAT_RGB565;
        _thumb_dsc.data_size = THUMB_DISP * THUMB_DISP * 2;
        _thumb_dsc.data      = _thumb_buf;
    }

    const uint8_t *src = (const uint8_t *)img_dsc->data;
    uint8_t *dst = _thumb_buf;
    for (int oy = 0; oy < THUMB_DISP; oy++) {
        int sy = (oy * sh + THUMB_DISP / 2) / THUMB_DISP;
        for (int ox = 0; ox < THUMB_DISP; ox++) {
            int sx = (ox * sw + THUMB_DISP / 2) / THUMB_DISP;
            int si = (sy * sw + sx) * 2;
            int oi = (oy * THUMB_DISP + ox) * 2;
            dst[oi]     = src[si];
            dst[oi + 1] = src[si + 1];
        }
    }

    lv_img_set_src(_img_thumb, &_thumb_dsc);
    lv_obj_center(_img_thumb);
    lv_obj_clear_flag(_img_thumb, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(_thumb_ph, LV_OBJ_FLAG_HIDDEN);
    lv_obj_invalidate(_img_thumb);
}

void ScreenStatus::clearThumbnail() {
    lv_obj_add_flag(_img_thumb, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(_thumb_ph, LV_OBJ_FLAG_HIDDEN);
    lv_obj_center(_thumb_ph);
    lv_obj_invalidate(_preview_card);
}

// ─────────────────────────────────────────────────────────────
void ScreenStatus::_updateControls(PrintState state) {
    bool active = (state == PrintState::RUNNING ||
                   state == PrintState::PAUSE   ||
                   state == PrintState::PREPARE);

    if (active) {
        lv_obj_clear_flag(_btn_pause, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(_btn_stop,  LV_OBJ_FLAG_HIDDEN);

        if (state == PrintState::PAUSE) {
            lv_label_set_text(_lbl_pause_btn, LV_SYMBOL_PLAY "  Resume");
            lv_obj_set_style_bg_color(_btn_pause, UI_COLOR_ACCENT_DARK, 0);
            lv_obj_set_style_border_color(_btn_pause, UI_COLOR_ACCENT, 0);
        } else {
            lv_label_set_text(_lbl_pause_btn, LV_SYMBOL_PAUSE "  Pause");
            lv_obj_set_style_bg_color(_btn_pause, UI_COLOR_AMBER, 0);
            lv_obj_set_style_border_color(_btn_pause, UI_COLOR_AMBER, 0);
        }
    } else {
        lv_obj_add_flag(_btn_pause, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(_btn_stop,  LV_OBJ_FLAG_HIDDEN);
    }
    _last_state = state;
}

// ── Pause / Resume button handler ────────────────────────────
void ScreenStatus::_pause_btn_cb(lv_event_t *e) {
    auto *self = (ScreenStatus *)lv_event_get_user_data(e);
    if (self->_last_state == PrintState::PAUSE) {
        if (self->_resume_cb) self->_resume_cb();
    } else {
        if (self->_pause_cb)  self->_pause_cb();
    }
}

// ── Stop button handler ───────────────────────────────────────
void ScreenStatus::_stop_btn_cb(lv_event_t *e) {
    auto *self = (ScreenStatus *)lv_event_get_user_data(e);
    if (self->_stop_cb) self->_stop_cb();
}

// ── Back button handler ────────────────────────────────────────
void ScreenStatus::_back_btn_cb(lv_event_t *e) {
    if (lv_event_get_code(e) != LV_EVENT_CLICKED) return;
    auto *self = (ScreenStatus *)lv_event_get_user_data(e);
    if (self->_back_cb) self->_back_cb();
}

// ── Set printer name in header ────────────────────────────────
void ScreenStatus::setPrinterName(const char *name) {
    if (_lbl_printer) lv_label_set_text(_lbl_printer, name);
}

void ScreenStatus::setShowBack(bool show) {
    _show_back = show;
    if (!_btn_back) return;
    if (show) lv_obj_clear_flag(_btn_back, LV_OBJ_FLAG_HIDDEN);
    else      lv_obj_add_flag(_btn_back, LV_OBJ_FLAG_HIDDEN);
}
