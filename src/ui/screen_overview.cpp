#include "screen_overview.h"
#include "ui_theme.h"
#include <stdio.h>
#include <string.h>
#include <esp_heap_caps.h>

static const char *TAG = "overview";

static void _make_transparent(lv_obj_t *obj) {
    lv_obj_set_style_bg_opa(obj, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(obj, 0, 0);
    lv_obj_set_style_radius(obj, 0, 0);
    lv_obj_set_style_shadow_width(obj, 0, 0);
    lv_obj_set_style_pad_all(obj, 0, 0);
    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(obj, LV_OBJ_FLAG_CLICKABLE);
}

static lv_obj_t *_make_info_row(lv_obj_t *parent, const char *caption,
                                lv_obj_t **value_out, int cap_w) {
    lv_obj_t *row = lv_obj_create(parent);
    _make_transparent(row);
    lv_obj_set_width(row, lv_pct(100));
    lv_obj_set_height(row, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(row, 4, 0);

    lv_obj_t *cap = lv_label_create(row);
    lv_label_set_text(cap, caption);
    lv_obj_set_style_text_font(cap, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(cap, UI_COLOR_MUTED, 0);
    lv_obj_set_width(cap, cap_w);

    lv_obj_t *val = lv_label_create(row);
    lv_label_set_text(val, "-");
    lv_obj_set_style_text_font(val, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(val, UI_COLOR_TEXT, 0);
    lv_obj_set_style_text_align(val, LV_TEXT_ALIGN_RIGHT, 0);
    lv_label_set_long_mode(val, LV_LABEL_LONG_DOT);
    lv_obj_set_width(val, 0);
    lv_obj_set_flex_grow(val, 1);

    *value_out = val;
    return row;
}

static lv_obj_t *_make_info_column(lv_obj_t *parent) {
    lv_obj_t *col = lv_obj_create(parent);
    _make_transparent(col);
    lv_obj_set_width(col, 0);
    lv_obj_set_flex_grow(col, 1);
    lv_obj_set_height(col, lv_pct(100));
    lv_obj_set_flex_flow(col, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(col, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_style_pad_row(col, 2, 0);
    return col;
}

// ─────────────────────────────────────────────────────────────
void ScreenOverview::create(lv_obj_t *parent) {
    _root = lv_obj_create(parent);
    lv_obj_set_size(_root, UI_CONTENT_W, UI_CONTENT_H);
    lv_obj_align(_root, LV_ALIGN_TOP_LEFT, 0, 0);
    lv_obj_set_style_bg_color(_root, UI_COLOR_BG, 0);
    lv_obj_set_style_bg_opa(_root, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(_root, 0, 0);
    lv_obj_set_style_pad_all(_root, 0, 0);
    lv_obj_set_style_radius(_root, 0, 0);
    lv_obj_clear_flag(_root, LV_OBJ_FLAG_SCROLLABLE);

    // Title bar (28 px, matches SpoolBuddy subpage/tab headers)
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
    lv_label_set_text(title, "Status");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(title, UI_COLOR_ACCENT, 0);
    lv_obj_set_style_text_align(title, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_size(title, UI_CONTENT_W, 28);
    lv_obj_center(title);

    // Empty-state label
    _lbl_empty = lv_label_create(_root);
    lv_label_set_text(_lbl_empty, LV_SYMBOL_SETTINGS "  No printers configured");
    lv_obj_set_style_text_font(_lbl_empty, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(_lbl_empty, UI_COLOR_MUTED, 0);
    lv_obj_align(_lbl_empty, LV_ALIGN_CENTER, 0, 14);
}

// ─────────────────────────────────────────────────────────────
void ScreenOverview::setNumPrinters(int n) {
    _num_printers = (n > MAX_PRINTERS) ? MAX_PRINTERS : (n < 0 ? 0 : n);

    if (_num_printers == 0) {
        for (int i = 0; i < MAX_PRINTERS; i++) {
            if (_cards[i].root) lv_obj_add_flag(_cards[i].root, LV_OBJ_FLAG_HIDDEN);
        }
        lv_obj_clear_flag(_lbl_empty, LV_OBJ_FLAG_HIDDEN);
        return;
    }
    lv_obj_add_flag(_lbl_empty, LV_OBJ_FLAG_HIDDEN);
    _buildLayout();
}

// ─────────────────────────────────────────────────────────────
void ScreenOverview::_createCard(int idx) {
    Card &c = _cards[idx];

    c.root = lv_obj_create(_root);
    lv_obj_set_style_bg_color(c.root, UI_COLOR_BAR, 0);
    lv_obj_set_style_bg_opa(c.root, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(c.root, 6, 0);
    lv_obj_set_style_border_color(c.root, UI_COLOR_BORDER, 0);
    lv_obj_set_style_border_width(c.root, 1, 0);
    lv_obj_set_style_border_opa(c.root, LV_OPA_COVER, 0);
    lv_obj_set_style_shadow_width(c.root, 0, 0);
    lv_obj_set_style_pad_all(c.root, 0, 0);
    lv_obj_clear_flag(c.root, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(c.root, _card_static_cb, LV_EVENT_CLICKED, this);

    // Status dot
    c.dot = lv_obj_create(c.root);
    lv_obj_set_size(c.dot, 10, 10);
    lv_obj_set_style_radius(c.dot, 5, 0);
    lv_obj_set_style_bg_color(c.dot, UI_COLOR_DIM, 0);
    lv_obj_set_style_bg_opa(c.dot, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(c.dot, 0, 0);
    lv_obj_set_style_pad_all(c.dot, 0, 0);
    lv_obj_clear_flag(c.dot, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(c.dot, LV_OBJ_FLAG_CLICKABLE);

    // Name
    c.lbl_name = lv_label_create(c.root);
    lv_label_set_text(c.lbl_name, "---");
    lv_obj_set_style_text_color(c.lbl_name, UI_COLOR_TEXT, 0);
    lv_label_set_long_mode(c.lbl_name, LV_LABEL_LONG_DOT);

    // State
    c.lbl_state = lv_label_create(c.root);
    lv_label_set_text(c.lbl_state, "IDLE");
    lv_obj_set_style_text_color(c.lbl_state, UI_COLOR_MUTED, 0);
    lv_obj_set_style_text_align(c.lbl_state, LV_TEXT_ALIGN_RIGHT, 0);

    // Job
    c.lbl_job = lv_label_create(c.root);
    lv_label_set_text(c.lbl_job, "No active print");
    lv_obj_set_style_text_color(c.lbl_job, UI_COLOR_MUTED, 0);
    lv_label_set_long_mode(c.lbl_job, LV_LABEL_LONG_DOT);

    // Thumbnail box
    c.thumb_box = lv_obj_create(c.root);
    lv_obj_set_style_bg_color(c.thumb_box, UI_COLOR_CARD_INNER, 0);
    lv_obj_set_style_bg_opa(c.thumb_box, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(c.thumb_box, UI_COLOR_BORDER, 0);
    lv_obj_set_style_border_width(c.thumb_box, 1, 0);
    lv_obj_set_style_border_opa(c.thumb_box, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(c.thumb_box, 6, 0);
    lv_obj_set_style_pad_all(c.thumb_box, 0, 0);
    lv_obj_set_style_clip_corner(c.thumb_box, true, 0);
    lv_obj_clear_flag(c.thumb_box, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(c.thumb_box, LV_OBJ_FLAG_CLICKABLE);

    c.thumb_ph = lv_label_create(c.thumb_box);
    lv_label_set_text(c.thumb_ph, LV_SYMBOL_IMAGE);
    lv_obj_set_style_text_color(c.thumb_ph, UI_COLOR_DIM, 0);
    lv_obj_center(c.thumb_ph);

    c.img_thumb = lv_img_create(c.thumb_box);
    lv_obj_set_pos(c.img_thumb, 0, 0);
    lv_obj_set_style_radius(c.img_thumb, 6, 0);
    lv_obj_set_style_clip_corner(c.img_thumb, true, 0);
    lv_obj_add_flag(c.img_thumb, LV_OBJ_FLAG_HIDDEN);

    // Large detail container (single column, 6 rows)
    c.info_large = lv_obj_create(c.root);
    _make_transparent(c.info_large);
    lv_obj_set_flex_flow(c.info_large, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(c.info_large, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_style_pad_row(c.info_large, 3, 0);
    _make_info_row(c.info_large, "Nozzle",    &c.lg_nozzle,  62);
    _make_info_row(c.info_large, "Bed",       &c.lg_bed,     62);
    _make_info_row(c.info_large, "Chamber",   &c.lg_chamber, 62);
    _make_info_row(c.info_large, "Layers",    &c.lg_layers,  62);
    _make_info_row(c.info_large, "Remaining", &c.lg_remain,  62);
    _make_info_row(c.info_large, "Speed",     &c.lg_speed,   62);

    // Compact detail container (2 columns × 3 rows)
    c.info_compact = lv_obj_create(c.root);
    _make_transparent(c.info_compact);
    lv_obj_set_flex_flow(c.info_compact, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(c.info_compact, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_style_pad_column(c.info_compact, 10, 0);

    lv_obj_t *col1 = _make_info_column(c.info_compact);
    _make_info_row(col1, "Nozzle",  &c.sm_nozzle,  52);
    _make_info_row(col1, "Bed",     &c.sm_bed,     52);
    _make_info_row(col1, "Chamber", &c.sm_chamber, 52);

    lv_obj_t *col2 = _make_info_column(c.info_compact);
    _make_info_row(col2, "Layers", &c.sm_layers, 52);
    _make_info_row(col2, "Speed",  &c.sm_speed,  52);
    _make_info_row(col2, "Left",   &c.sm_remain, 52);

    // Progress bar + percent
    c.bar_prog = lv_bar_create(c.root);
    lv_bar_set_range(c.bar_prog, 0, 100);
    lv_bar_set_value(c.bar_prog, 0, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(c.bar_prog, UI_COLOR_BORDER, 0);
    lv_obj_set_style_bg_opa(c.bar_prog, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(c.bar_prog, UI_COLOR_ACCENT, LV_PART_INDICATOR);
    lv_obj_set_style_bg_opa(c.bar_prog, LV_OPA_COVER, LV_PART_INDICATOR);
    lv_obj_set_style_radius(c.bar_prog, 4, 0);
    lv_obj_set_style_radius(c.bar_prog, 4, LV_PART_INDICATOR);
    lv_obj_clear_flag(c.bar_prog, LV_OBJ_FLAG_CLICKABLE);

    c.lbl_prog = lv_label_create(c.root);
    lv_label_set_text(c.lbl_prog, "0%");
    lv_obj_set_style_text_color(c.lbl_prog, UI_COLOR_ACCENT, 0);
    lv_obj_set_style_text_align(c.lbl_prog, LV_TEXT_ALIGN_RIGHT, 0);
    lv_obj_set_height(c.lbl_prog, 18);
}

// ─────────────────────────────────────────────────────────────
void ScreenOverview::_layoutCard(int idx, int cw, int ch, bool compact) {
    Card &c = _cards[idx];
    c.compact = compact;

    lv_obj_set_style_text_font(c.lbl_name, compact ? &lv_font_montserrat_16 : &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_font(c.lbl_state, compact ? &lv_font_montserrat_12 : &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_font(c.lbl_job, compact ? &lv_font_montserrat_12 : &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_font(c.lbl_prog, compact ? &lv_font_montserrat_14 : &lv_font_montserrat_16, 0);

    lv_obj_set_pos(c.dot, 10, compact ? 13 : 17);
    lv_obj_set_pos(c.lbl_name, 26, compact ? 5 : 8);
    lv_obj_set_width(c.lbl_name, cw - 26 - 86);
    lv_obj_set_width(c.lbl_state, 78);
    lv_obj_align(c.lbl_state, LV_ALIGN_TOP_RIGHT, -10, compact ? 7 : 11);
    lv_obj_set_pos(c.lbl_job, 10, compact ? 26 : 36);
    lv_obj_set_width(c.lbl_job, cw - 20);

    if (compact) {
        lv_obj_add_flag(c.info_large, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(c.info_compact, LV_OBJ_FLAG_HIDDEN);

        lv_obj_set_pos(c.thumb_box, 10, 46);
        lv_obj_set_size(c.thumb_box, 64, 64);
        lv_obj_set_size(c.img_thumb, 64, 64);
        lv_obj_set_pos(c.img_thumb, 0, 0);
        lv_obj_set_style_text_font(c.thumb_ph, &lv_font_montserrat_24, 0);
        lv_obj_center(c.thumb_ph);

        lv_obj_set_pos(c.info_compact, 82, 45);
        lv_obj_set_size(c.info_compact, cw - 82 - 10, 66);

        lv_obj_set_pos(c.bar_prog, 10, ch - 20);
        lv_obj_set_size(c.bar_prog, cw - 20 - 52, 8);
        lv_obj_set_style_radius(c.bar_prog, 4, 0);
        lv_obj_set_style_radius(c.bar_prog, 4, LV_PART_INDICATOR);
        lv_obj_set_pos(c.lbl_prog, cw - 10 - 44, ch - 25);
        lv_obj_set_size(c.lbl_prog, 44, 18);
    } else {
        lv_obj_clear_flag(c.info_large, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(c.info_compact, LV_OBJ_FLAG_HIDDEN);

        int bar_top = ch - 20;
        int body_top = 50;
        int body_h = bar_top - body_top;
        int thumb_size = 136;
        int thumb_y = body_top + (body_h - thumb_size) / 2;
        if (thumb_y < body_top) thumb_y = body_top;

        lv_obj_set_pos(c.thumb_box, 12, thumb_y);
        lv_obj_set_size(c.thumb_box, thumb_size, thumb_size);
        lv_obj_set_size(c.img_thumb, thumb_size, thumb_size);
        lv_obj_set_pos(c.img_thumb, 0, 0);
        lv_obj_set_style_text_font(c.thumb_ph, &lv_font_montserrat_36, 0);
        lv_obj_center(c.thumb_ph);

        int info_x = 12 + thumb_size + 14;
        int info_h = 140;
        int info_y = body_top + (body_h - info_h) / 2;
        if (info_y < body_top) info_y = body_top;
        lv_obj_set_pos(c.info_large, info_x, info_y);
        lv_obj_set_size(c.info_large, cw - info_x - 12, info_h);

        lv_obj_set_pos(c.bar_prog, 12, bar_top);
        lv_obj_set_size(c.bar_prog, cw - 24 - 54, 8);
        lv_obj_set_style_radius(c.bar_prog, 4, 0);
        lv_obj_set_style_radius(c.bar_prog, 4, LV_PART_INDICATOR);
        lv_obj_set_pos(c.lbl_prog, cw - 12 - 46, bar_top - 5);
        lv_obj_set_size(c.lbl_prog, 46, 18);
    }
}

// ─────────────────────────────────────────────────────────────
void ScreenOverview::_buildLayout() {
    int cols = (_num_printers == 1) ? 1 : 2;
    int rows = (_num_printers <= 2) ? _num_printers : 2;
    if (rows < 1) rows = 1;
    bool compact = (rows > 1);

    const int pad = 8;
    const int gap = 8;
    const int title_h = 28;
    int area_h = UI_CONTENT_H - title_h;
    int cw = (UI_CONTENT_W - pad * 2 - gap * (cols - 1)) / cols;
    int ch = (area_h - pad * 2 - gap * (rows - 1)) / rows;

    for (int i = 0; i < _num_printers; i++) {
        int col = i % cols;
        int row = i / cols;
        int x = pad + col * (cw + gap);
        int y = title_h + pad + row * (ch + gap);

        if (!_cards[i].root) _createCard(i);
        lv_obj_set_pos(_cards[i].root, x, y);
        lv_obj_set_size(_cards[i].root, cw, ch);
        _layoutCard(i, cw, ch, compact);
        lv_obj_clear_flag(_cards[i].root, LV_OBJ_FLAG_HIDDEN);
    }

    for (int i = _num_printers; i < MAX_PRINTERS; i++) {
        if (_cards[i].root) lv_obj_add_flag(_cards[i].root, LV_OBJ_FLAG_HIDDEN);
    }
}

// ─────────────────────────────────────────────────────────────
void ScreenOverview::updateCard(int idx, const PrinterStatus &s) {
    if (idx < 0 || idx >= MAX_PRINTERS || !_cards[idx].root) return;

    Card &c = _cards[idx];
    char buf[64];

    lv_label_set_text(c.lbl_state, s.state_str[0] ? s.state_str : "IDLE");

    if (strlen(s.name) > 0) lv_label_set_text(c.lbl_name, s.name);
    else if (strlen(s.ip) > 0) lv_label_set_text(c.lbl_name, s.ip);
    else {
        snprintf(buf, sizeof(buf), "Printer %d", idx + 1);
        lv_label_set_text(c.lbl_name, buf);
    }

    if (strlen(s.job_name) > 0) {
        lv_label_set_text(c.lbl_job, s.job_name);
        lv_obj_set_style_text_color(c.lbl_job, UI_COLOR_ACCENT, 0);
    } else {
        lv_label_set_text(c.lbl_job, "No active print");
        lv_obj_set_style_text_color(c.lbl_job, UI_COLOR_MUTED, 0);
    }

    lv_bar_set_value(c.bar_prog, s.progress, LV_ANIM_ON);
    snprintf(buf, sizeof(buf), "%u%%", s.progress);
    lv_label_set_text(c.lbl_prog, buf);

    uint16_t h = s.remaining_min / 60;
    uint16_t m = s.remaining_min % 60;

    // Large card: full units
    if (s.temp_nozzle_t > 0.5f)
        snprintf(buf, sizeof(buf), "%.0f°C / %.0f°C", s.temp_nozzle, s.temp_nozzle_t);
    else
        snprintf(buf, sizeof(buf), "%.0f°C", s.temp_nozzle);
    lv_label_set_text(c.lg_nozzle, buf);

    if (s.temp_bed_t > 0.5f)
        snprintf(buf, sizeof(buf), "%.0f°C / %.0f°C", s.temp_bed, s.temp_bed_t);
    else
        snprintf(buf, sizeof(buf), "%.0f°C", s.temp_bed);
    lv_label_set_text(c.lg_bed, buf);

    snprintf(buf, sizeof(buf), "%.0f°C", s.temp_chamber);
    lv_label_set_text(c.lg_chamber, buf);

    snprintf(buf, sizeof(buf), "%u / %u", s.layer_cur, s.layer_total);
    lv_label_set_text(c.lg_layers, buf);

    if (h > 0) snprintf(buf, sizeof(buf), "%uh %02um", h, m);
    else       snprintf(buf, sizeof(buf), "%um", m);
    lv_label_set_text(c.lg_remain, buf);

    snprintf(buf, sizeof(buf), "%u%%", s.speed_pct);
    lv_label_set_text(c.lg_speed, buf);

    // Compact card: condensed values
    if (s.temp_nozzle_t > 0.5f)
        snprintf(buf, sizeof(buf), "%.0f/%.0f°", s.temp_nozzle, s.temp_nozzle_t);
    else
        snprintf(buf, sizeof(buf), "%.0f°", s.temp_nozzle);
    lv_label_set_text(c.sm_nozzle, buf);

    if (s.temp_bed_t > 0.5f)
        snprintf(buf, sizeof(buf), "%.0f/%.0f°", s.temp_bed, s.temp_bed_t);
    else
        snprintf(buf, sizeof(buf), "%.0f°", s.temp_bed);
    lv_label_set_text(c.sm_bed, buf);

    snprintf(buf, sizeof(buf), "%.0f°", s.temp_chamber);
    lv_label_set_text(c.sm_chamber, buf);

    snprintf(buf, sizeof(buf), "%u/%u", s.layer_cur, s.layer_total);
    lv_label_set_text(c.sm_layers, buf);

    snprintf(buf, sizeof(buf), "%u%%", s.speed_pct);
    lv_label_set_text(c.sm_speed, buf);

    if (h > 0) snprintf(buf, sizeof(buf), "%uh%02u", h, m);
    else       snprintf(buf, sizeof(buf), "%um", m);
    lv_label_set_text(c.sm_remain, buf);

    // State colours + active card highlight
    lv_color_t sc = ui_state_color(s.state);
    lv_obj_set_style_text_color(c.lbl_state, sc, 0);
    lv_obj_set_style_bg_color(c.dot, sc, 0);
    lv_obj_set_style_bg_color(c.bar_prog, sc, LV_PART_INDICATOR);
    lv_obj_set_style_text_color(c.lbl_prog, (s.state == PrintState::IDLE) ? UI_COLOR_MUTED : sc, 0);

    bool highlight = (s.state == PrintState::RUNNING || s.state == PrintState::PREPARE ||
                      s.state == PrintState::PAUSE || s.state == PrintState::FAILED);
    lv_obj_set_style_border_color(c.root, highlight ? sc : UI_COLOR_BORDER, 0);
}

// ─────────────────────────────────────────────────────────────
void ScreenOverview::setThumbnail(int idx, const lv_img_dsc_t *dsc) {
    if (idx < 0 || idx >= MAX_PRINTERS || !_cards[idx].root || !dsc) return;
    Card &c = _cards[idx];
    int target = c.compact ? 64 : 136;

    if (!c.thumb_buf || c.thumb_size != target) {
        c.thumb_buf = (uint8_t *)heap_caps_malloc(target * target * 2, MALLOC_CAP_SPIRAM);
        if (!c.thumb_buf) return;
        c.thumb_size = target;
        c.thumb_dsc.header.w   = target;
        c.thumb_dsc.header.h   = target;
        c.thumb_dsc.header.cf  = LV_COLOR_FORMAT_RGB565;
        c.thumb_dsc.data_size  = target * target * 2;
        c.thumb_dsc.data       = c.thumb_buf;
    }

    int sw = dsc->header.w, sh = dsc->header.h;
    if (sw <= 0 || sh <= 0) return;
    const uint8_t *src = (const uint8_t *)dsc->data;
    uint8_t *dst = c.thumb_buf;
    for (int oy = 0; oy < target; oy++) {
        int sy = (oy * sh + target / 2) / target;
        for (int ox = 0; ox < target; ox++) {
            int sx = (ox * sw + target / 2) / target;
            int si = (sy * sw + sx) * 2;
            int oi = (oy * target + ox) * 2;
            dst[oi]     = src[si];
            dst[oi + 1] = src[si + 1];
        }
    }
    lv_img_set_src(c.img_thumb, &c.thumb_dsc);
    lv_obj_set_size(c.img_thumb, target, target);
    lv_obj_clear_flag(c.img_thumb, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(c.thumb_ph, LV_OBJ_FLAG_HIDDEN);
    lv_obj_invalidate(c.img_thumb);
}

void ScreenOverview::clearThumbnail(int idx) {
    if (idx < 0 || idx >= MAX_PRINTERS || !_cards[idx].root) return;
    Card &c = _cards[idx];
    lv_obj_add_flag(c.img_thumb, LV_OBJ_FLAG_HIDDEN);
    lv_obj_clear_flag(c.thumb_ph, LV_OBJ_FLAG_HIDDEN);
    lv_obj_center(c.thumb_ph);
    lv_obj_invalidate(c.thumb_box);
}

// ─────────────────────────────────────────────────────────────
void ScreenOverview::_card_static_cb(lv_event_t *e) {
    auto *self = (ScreenOverview *)lv_event_get_user_data(e);
    lv_obj_t *target = lv_event_get_target_obj(e);
    for (int i = 0; i < self->_num_printers; i++) {
        if (self->_cards[i].root == target) {
            if (self->_tap_cb) self->_tap_cb(i);
            return;
        }
    }
}
