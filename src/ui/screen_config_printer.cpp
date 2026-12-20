#include "screen_config_printer.h"
#include "config.h"
#include "ui_theme.h"
#include <Preferences.h>
#include <stdio.h>
#include <string.h>

static const int SCROLL_FULL_H = 252;
static const int SCROLL_KB_H   = 130;
static const int KEYBOARD_H    = 180;

// ─────────────────────────────────────────────────────────────
void ScreenConfigPrinter::create(lv_obj_t *parent) {
    _root = lv_obj_create(parent);
    lv_obj_set_size(_root, UI_CONTENT_W, UI_CONTENT_H);
    lv_obj_align(_root, LV_ALIGN_TOP_LEFT, 0, 0);
    lv_obj_set_style_bg_color(_root, UI_COLOR_BG, 0);
    lv_obj_set_style_bg_opa(_root, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(_root, 0, 0);
    lv_obj_set_style_pad_all(_root, 0, 0);
    lv_obj_set_style_radius(_root, 0, 0);
    lv_obj_clear_flag(_root, LV_OBJ_FLAG_SCROLLABLE);

    // ── Title bar (28 px) ─────────────────────────────────────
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
    lv_label_set_text(title, "Printer Settings");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(title, UI_COLOR_ACCENT, 0);
    lv_obj_set_style_text_align(title, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_size(title, UI_CONTENT_W, 28);
    lv_obj_center(title);

    // ── Content scroller ─────────────────────────────────────
    _scroll = lv_obj_create(_root);
    lv_obj_set_size(_scroll, UI_CONTENT_W - 24, SCROLL_FULL_H);
    lv_obj_set_pos(_scroll, 12, 34);
    lv_obj_set_style_bg_opa(_scroll, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(_scroll, 0, 0);
    lv_obj_set_style_radius(_scroll, 0, 0);
    lv_obj_set_style_pad_all(_scroll, 0, 0);
    lv_obj_set_scrollbar_mode(_scroll, LV_SCROLLBAR_MODE_AUTO);
    lv_obj_set_flex_flow(_scroll, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(_scroll, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_style_pad_row(_scroll, 6, 0);

    // ── Printer count card ────────────────────────────────────
    lv_obj_t *count_card = lv_obj_create(_scroll);
    lv_obj_set_width(count_card, lv_pct(100));
    lv_obj_set_height(count_card, 50);
    ui_style_card(count_card, 6);
    lv_obj_set_style_pad_left(count_card, 12, 0);
    lv_obj_set_style_pad_right(count_card, 10, 0);
    lv_obj_set_style_pad_top(count_card, 0, 0);
    lv_obj_set_style_pad_bottom(count_card, 0, 0);
    lv_obj_set_flex_flow(count_card, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(count_card, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(count_card, 6, 0);

    lv_obj_t *lbl_count_label = lv_label_create(count_card);
    lv_label_set_text(lbl_count_label, "Number of printers");
    lv_obj_set_style_text_font(lbl_count_label, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_color(lbl_count_label, UI_COLOR_TEXT, 0);
    lv_obj_set_flex_grow(lbl_count_label, 1);

    _btn_minus = lv_btn_create(count_card);
    lv_obj_set_size(_btn_minus, 34, 30);
    lv_obj_set_style_bg_color(_btn_minus, UI_COLOR_CARD_INNER, 0);
    lv_obj_set_style_bg_opa(_btn_minus, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(_btn_minus, UI_COLOR_BORDER, 0);
    lv_obj_set_style_border_width(_btn_minus, 1, 0);
    lv_obj_set_style_radius(_btn_minus, 6, 0);
    lv_obj_set_style_shadow_width(_btn_minus, 0, 0);
    lv_obj_set_style_pad_all(_btn_minus, 0, 0);
    lv_obj_clear_flag(_btn_minus, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(_btn_minus, _count_btn_cb, LV_EVENT_CLICKED, this);
    lv_obj_t *lbl_minus = lv_label_create(_btn_minus);
    lv_label_set_text(lbl_minus, "-");
    lv_obj_set_style_text_font(lbl_minus, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(lbl_minus, UI_COLOR_TEXT, 0);
    lv_obj_center(lbl_minus);

    _lbl_count = lv_label_create(count_card);
    lv_label_set_text(_lbl_count, "1");
    lv_obj_set_style_text_font(_lbl_count, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(_lbl_count, UI_COLOR_ACCENT, 0);
    lv_obj_set_style_text_align(_lbl_count, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_width(_lbl_count, 32);

    _btn_plus = lv_btn_create(count_card);
    lv_obj_set_size(_btn_plus, 34, 30);
    lv_obj_set_style_bg_color(_btn_plus, UI_COLOR_CARD_INNER, 0);
    lv_obj_set_style_bg_opa(_btn_plus, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(_btn_plus, UI_COLOR_BORDER, 0);
    lv_obj_set_style_border_width(_btn_plus, 1, 0);
    lv_obj_set_style_radius(_btn_plus, 6, 0);
    lv_obj_set_style_shadow_width(_btn_plus, 0, 0);
    lv_obj_set_style_pad_all(_btn_plus, 0, 0);
    lv_obj_clear_flag(_btn_plus, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(_btn_plus, _count_btn_cb, LV_EVENT_CLICKED, this);
    lv_obj_t *lbl_plus = lv_label_create(_btn_plus);
    lv_label_set_text(lbl_plus, "+");
    lv_obj_set_style_text_font(lbl_plus, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(lbl_plus, UI_COLOR_TEXT, 0);
    lv_obj_center(lbl_plus);

    // ── Status label (bottom-left) ───────────────────────────
    _lbl_status = lv_label_create(_root);
    lv_obj_set_pos(_lbl_status, 12, 310);
    lv_obj_set_size(_lbl_status, 560, 22);
    lv_obj_set_style_text_font(_lbl_status, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(_lbl_status, UI_COLOR_MUTED, 0);
    lv_label_set_long_mode(_lbl_status, LV_LABEL_LONG_SCROLL_CIRCULAR);
    lv_label_set_text(_lbl_status, "");

    // ── Keyboard (hidden by default) ─────────────────────────
    _kb = lv_keyboard_create(_root);
    lv_obj_set_size(_kb, UI_CONTENT_W, KEYBOARD_H);
    lv_obj_align(_kb, LV_ALIGN_BOTTOM_LEFT, 0, 0);
    lv_obj_set_style_bg_color(_kb, UI_COLOR_BAR, 0);
    lv_obj_set_style_border_width(_kb, 0, 0);
    lv_obj_set_style_radius(_kb, 0, 0);
    lv_obj_set_style_pad_all(_kb, 4, 0);
    lv_obj_add_flag(_kb, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_event_cb(_kb, _kb_event_cb, LV_EVENT_ALL, this);

    // ── Bottom: Save button ───────────────────────────────────
    lv_obj_t *btn = lv_btn_create(_root);
    lv_obj_set_pos(btn, UI_CONTENT_W - 12 - 200, 298);
    lv_obj_set_size(btn, 200, 42);
    ui_style_accent_btn(btn);
    lv_obj_add_event_cb(btn, _save_event_cb, LV_EVENT_CLICKED, this);

    lv_obj_t *btn_lbl = lv_label_create(btn);
    lv_label_set_text(btn_lbl, LV_SYMBOL_SAVE "  Save");
    lv_obj_set_style_text_font(btn_lbl, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_color(btn_lbl, lv_color_white(), 0);
    lv_obj_center(btn_lbl);

    // Initialise fields
    _rebuildFields();
}

// ─────────────────────────────────────────────────────────────
void ScreenConfigPrinter::_rebuildFields() {
    for (int i = 0; i < MAX_PRINTERS; i++) {
        if (_fields[i].cont) {
            lv_obj_del(_fields[i].cont);
            _fields[i].cont = nullptr;
            _fields[i].ta_ip = nullptr;
            _fields[i].ta_serial = nullptr;
            _fields[i].ta_code = nullptr;
        }
    }

    for (int i = 0; i < _num_printers; i++) {
        lv_obj_t *card = lv_obj_create(_scroll);
        lv_obj_set_width(card, lv_pct(100));
        lv_obj_set_height(card, LV_SIZE_CONTENT);
        ui_style_card(card, 6);
        lv_obj_set_style_pad_top(card, 6, 0);
        lv_obj_set_style_pad_bottom(card, 6, 0);
        lv_obj_set_style_pad_left(card, 10, 0);
        lv_obj_set_style_pad_right(card, 10, 0);
        lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_style_pad_row(card, 4, 0);

        char title[32];
        snprintf(title, sizeof(title), "Printer %d", i + 1);
        lv_obj_t *lbl_title = lv_label_create(card);
        lv_label_set_text(lbl_title, title);
        lv_obj_set_style_text_font(lbl_title, &lv_font_montserrat_16, 0);
        lv_obj_set_style_text_color(lbl_title, UI_COLOR_ACCENT, 0);

        lv_obj_t *row = lv_obj_create(card);
        lv_obj_set_width(row, lv_pct(100));
        lv_obj_set_height(row, LV_SIZE_CONTENT);
        lv_obj_set_style_bg_opa(row, LV_OPA_TRANSP, 0);
        lv_obj_set_style_border_width(row, 0, 0);
        lv_obj_set_style_radius(row, 0, 0);
        lv_obj_set_style_shadow_width(row, 0, 0);
        lv_obj_set_style_pad_all(row, 0, 0);
        lv_obj_clear_flag(row, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_clear_flag(row, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_style_pad_column(row, 8, 0);

        _fields[i].ta_ip     = _makeField(row, "IP Address", false);
        _fields[i].ta_serial = _makeField(row, "Serial Number", false);
        _fields[i].ta_code   = _makeField(row, "Access Code", true);
        _fields[i].cont = card;
    }

    // Update +/- button states
    lv_obj_set_style_bg_color(_btn_minus,
        (_num_printers <= 1) ? UI_COLOR_BAR : UI_COLOR_CARD_INNER, 0);
    lv_obj_set_style_border_color(_btn_minus,
        (_num_printers <= 1) ? UI_COLOR_BAR : UI_COLOR_BORDER, 0);
    lv_obj_set_style_bg_color(_btn_plus,
        (_num_printers >= MAX_PRINTERS) ? UI_COLOR_BAR : UI_COLOR_CARD_INNER, 0);
    lv_obj_set_style_border_color(_btn_plus,
        (_num_printers >= MAX_PRINTERS) ? UI_COLOR_BAR : UI_COLOR_BORDER, 0);

    char buf[4];
    snprintf(buf, sizeof(buf), "%d", _num_printers);
    lv_label_set_text(_lbl_count, buf);
}

// ─────────────────────────────────────────────────────────────
lv_obj_t *ScreenConfigPrinter::_makeField(lv_obj_t *parent,
                                           const char *label_text,
                                           bool password) {
    lv_obj_t *col = lv_obj_create(parent);
    lv_obj_set_width(col, 0);
    lv_obj_set_flex_grow(col, 1);
    lv_obj_set_height(col, LV_SIZE_CONTENT);
    lv_obj_set_style_bg_opa(col, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(col, 0, 0);
    lv_obj_set_style_radius(col, 0, 0);
    lv_obj_set_style_shadow_width(col, 0, 0);
    lv_obj_set_style_pad_all(col, 0, 0);
    lv_obj_clear_flag(col, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(col, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_flex_flow(col, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(col, 2, 0);

    lv_obj_t *lbl = lv_label_create(col);
    lv_label_set_text(lbl, label_text);
    lv_obj_set_style_text_font(lbl, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(lbl, UI_COLOR_MUTED, 0);

    lv_obj_t *ta = lv_textarea_create(col);
    lv_obj_set_width(ta, lv_pct(100));
    lv_obj_set_height(ta, 32);
    lv_textarea_set_one_line(ta, true);
    lv_textarea_set_password_mode(ta, password);
    if (password) lv_textarea_set_placeholder_text(ta, "8 digits");
    else if (strstr(label_text, "IP")) lv_textarea_set_placeholder_text(ta, "192.168.1.50");
    else lv_textarea_set_placeholder_text(ta, "01P00A...");
    lv_obj_set_style_bg_color(ta, UI_COLOR_CARD_INNER, 0);
    lv_obj_set_style_bg_opa(ta, LV_OPA_COVER, 0);
    lv_obj_set_style_text_font(ta, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_color(ta, UI_COLOR_TEXT, 0);
    lv_obj_set_style_text_color(ta, UI_COLOR_MUTED, LV_PART_TEXTAREA_PLACEHOLDER);
    lv_obj_set_style_radius(ta, 6, 0);
    lv_obj_set_style_border_width(ta, 1, 0);
    lv_obj_set_style_border_color(ta, UI_COLOR_BORDER, 0);
    lv_obj_set_style_border_color(ta, UI_COLOR_ACCENT, LV_STATE_FOCUSED);
    lv_obj_set_style_pad_hor(ta, 8, 0);
    lv_obj_set_style_pad_ver(ta, 4, 0);
    lv_obj_add_event_cb(ta, _ta_event_cb, LV_EVENT_ALL, this);

    return ta;
}

// ─────────────────────────────────────────────────────────────
void ScreenConfigPrinter::loadValues(const PrinterConfig configs[], int count) {
    _num_printers = count;
    if (_num_printers < 1 || _num_printers > MAX_PRINTERS) _num_printers = 1;
    _rebuildFields();
    for (int i = 0; i < _num_printers && i < MAX_PRINTERS; i++) {
        if (_fields[i].ta_ip)     lv_textarea_set_text(_fields[i].ta_ip,     configs[i].ip);
        if (_fields[i].ta_serial) lv_textarea_set_text(_fields[i].ta_serial, configs[i].serial);
        if (_fields[i].ta_code)   lv_textarea_set_text(_fields[i].ta_code,   configs[i].code);
    }
}

void ScreenConfigPrinter::_restoreScrollHeight() {
    if (_scroll) lv_obj_set_height(_scroll, SCROLL_FULL_H);
}

// ── Event: textarea focused → show keyboard ──────────────────
void ScreenConfigPrinter::_ta_event_cb(lv_event_t *e) {
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t *ta = lv_event_get_target_obj(e);
    auto *self = (ScreenConfigPrinter *)lv_event_get_user_data(e);

    if (code == LV_EVENT_FOCUSED) {
        lv_keyboard_set_textarea(self->_kb, ta);
        lv_obj_set_height(self->_scroll, SCROLL_KB_H);
        lv_obj_clear_flag(self->_kb, LV_OBJ_FLAG_HIDDEN);
        lv_obj_move_foreground(self->_kb);
        lv_obj_scroll_to_view_recursive(ta, LV_ANIM_ON);
    }
    if (code == LV_EVENT_DEFOCUSED) {
        lv_obj_add_flag(self->_kb, LV_OBJ_FLAG_HIDDEN);
        lv_keyboard_set_textarea(self->_kb, nullptr);
        self->_restoreScrollHeight();
    }
}

// ── Event: keyboard ──────────────────────────────────────────
void ScreenConfigPrinter::_kb_event_cb(lv_event_t *e) {
    auto *self = (ScreenConfigPrinter *)lv_event_get_user_data(e);
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_READY || code == LV_EVENT_CANCEL) {
        lv_obj_add_flag(self->_kb, LV_OBJ_FLAG_HIDDEN);
        self->_restoreScrollHeight();
    }
}

// ── Event: +/- count buttons ─────────────────────────────────
void ScreenConfigPrinter::_count_btn_cb(lv_event_t *e) {
    if (lv_event_get_code(e) != LV_EVENT_CLICKED) return;
    auto *self = (ScreenConfigPrinter *)lv_event_get_user_data(e);
    lv_obj_t *btn = lv_event_get_target_obj(e);

    int old_count = self->_num_printers;
    bool is_plus = (btn == self->_btn_plus);
    bool is_minus = (btn == self->_btn_minus);
    if (is_plus && old_count >= MAX_PRINTERS) return;
    if (is_minus && old_count <= 1) return;
    if (!is_plus && !is_minus) return;

    // Preserve values already entered while switching the count
    char saved_ip[MAX_PRINTERS][64] = {};
    char saved_serial[MAX_PRINTERS][64] = {};
    char saved_code[MAX_PRINTERS][64] = {};
    for (int i = 0; i < old_count && i < MAX_PRINTERS; i++) {
        if (self->_fields[i].ta_ip)
            strlcpy(saved_ip[i], lv_textarea_get_text(self->_fields[i].ta_ip), sizeof(saved_ip[i]));
        if (self->_fields[i].ta_serial)
            strlcpy(saved_serial[i], lv_textarea_get_text(self->_fields[i].ta_serial), sizeof(saved_serial[i]));
        if (self->_fields[i].ta_code)
            strlcpy(saved_code[i], lv_textarea_get_text(self->_fields[i].ta_code), sizeof(saved_code[i]));
    }

    self->_num_printers += is_plus ? 1 : -1;
    self->_rebuildFields();

    int keep = old_count < self->_num_printers ? old_count : self->_num_printers;
    for (int i = 0; i < keep; i++) {
        if (self->_fields[i].ta_ip)     lv_textarea_set_text(self->_fields[i].ta_ip,     saved_ip[i]);
        if (self->_fields[i].ta_serial) lv_textarea_set_text(self->_fields[i].ta_serial, saved_serial[i]);
        if (self->_fields[i].ta_code)   lv_textarea_set_text(self->_fields[i].ta_code,   saved_code[i]);
    }
}

// ── Event: save button ────────────────────────────────────────
void ScreenConfigPrinter::_save_event_cb(lv_event_t *e) {
    lv_event_code_t code = lv_event_get_code(e);
    if (code != LV_EVENT_CLICKED) return;
    auto *self = (ScreenConfigPrinter *)lv_event_get_user_data(e);

    // Persist to NVS
    Preferences prefs;
    prefs.begin("bambu_mon", false);

    // Save count
    prefs.putInt("bam_count", self->_num_printers);

    // Save each printer's config
    for (int i = 0; i < self->_num_printers; i++) {
        char key[16];
        snprintf(key, sizeof(key), "bam_ip_%d", i);
        prefs.putString(key, self->_fields[i].ta_ip ?
            lv_textarea_get_text(self->_fields[i].ta_ip) : "");
        snprintf(key, sizeof(key), "bam_serial_%d", i);
        prefs.putString(key, self->_fields[i].ta_serial ?
            lv_textarea_get_text(self->_fields[i].ta_serial) : "");
        snprintf(key, sizeof(key), "bam_code_%d", i);
        prefs.putString(key, self->_fields[i].ta_code ?
            lv_textarea_get_text(self->_fields[i].ta_code) : "");
    }
    prefs.end();

    lv_label_set_text(self->_lbl_status,
        LV_SYMBOL_OK "  Settings saved! Reconnecting...");
    lv_obj_set_style_text_color(self->_lbl_status, UI_COLOR_ACCENT, 0);

    if (self->_save_cb) self->_save_cb();
}
