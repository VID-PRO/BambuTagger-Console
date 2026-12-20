#include "screen_config_wifi.h"
#include "config.h"
#include "ui_theme.h"
#include <Preferences.h>

static const int SCROLL_FULL_H = 252;
static const int SCROLL_KB_H   = 130;
static const int KEYBOARD_H    = 180;

// ─────────────────────────────────────────────────────────────
void ScreenConfigWiFi::create(lv_obj_t *parent) {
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
    lv_label_set_text(title, "WiFi Settings");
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
    lv_obj_set_scrollbar_mode(_scroll, LV_SCROLLBAR_MODE_OFF);
    lv_obj_set_flex_flow(_scroll, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(_scroll, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
    lv_obj_set_style_pad_row(_scroll, 6, 0);

    _ta_ssid = _makeField(_scroll, "WiFi SSID", false);
    _ta_pass = _makeField(_scroll, "WiFi Password", true);

    // ── Status label ─────────────────────────────────────────
    _lbl_status = lv_label_create(_scroll);
    lv_obj_set_width(_lbl_status, lv_pct(100));
    lv_obj_set_height(_lbl_status, 18);
    lv_obj_set_style_text_font(_lbl_status, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(_lbl_status, UI_COLOR_MUTED, 0);
    lv_obj_set_style_text_align(_lbl_status, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_long_mode(_lbl_status, LV_LABEL_LONG_SCROLL_CIRCULAR);
    lv_label_set_text(_lbl_status, "");

    // ── Firmware Upgrade button ──────────────────────────────
    _btn_upgrade = lv_btn_create(_scroll);
    lv_obj_set_width(_btn_upgrade, lv_pct(100));
    lv_obj_set_height(_btn_upgrade, 38);
    ui_style_accent_btn(_btn_upgrade);
    lv_obj_set_style_bg_color(_btn_upgrade, UI_COLOR_ACCENT_BG, 0);
    lv_obj_set_style_border_color(_btn_upgrade, UI_COLOR_ACCENT_DARK, 0);
    lv_obj_add_event_cb(_btn_upgrade, _upgrade_event_cb, LV_EVENT_CLICKED, this);

    lv_obj_t *up_lbl = lv_label_create(_btn_upgrade);
    lv_label_set_text(up_lbl, LV_SYMBOL_UPLOAD "  Firmware Upgrade");
    lv_obj_set_style_text_font(up_lbl, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(up_lbl, UI_COLOR_ACCENT, 0);
    lv_obj_center(up_lbl);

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

    // ── Progress overlay (outside scroll area) ───────────────
    _lbl_progress = lv_label_create(_root);
    lv_obj_set_width(_lbl_progress, UI_CONTENT_W - 24);
    lv_obj_set_height(_lbl_progress, 20);
    lv_obj_set_pos(_lbl_progress, 12, 270);
    lv_obj_set_style_bg_color(_lbl_progress, UI_COLOR_BG, 0);
    lv_obj_set_style_bg_opa(_lbl_progress, LV_OPA_COVER, 0);
    lv_obj_set_style_text_font(_lbl_progress, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_align(_lbl_progress, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_long_mode(_lbl_progress, LV_LABEL_LONG_SCROLL_CIRCULAR);
    lv_label_set_text(_lbl_progress, "");
    lv_obj_add_flag(_lbl_progress, LV_OBJ_FLAG_HIDDEN);

    // ── Bottom action row ─────────────────────────────────────
    lv_obj_t *btn_cal = lv_btn_create(_root);
    lv_obj_set_pos(btn_cal, 12, 298);
    lv_obj_set_size(btn_cal, 200, 42);
    ui_style_ghost_btn(btn_cal);
    lv_obj_add_event_cb(btn_cal, _cal_event_cb, LV_EVENT_CLICKED, this);

    lv_obj_t *cal_lbl = lv_label_create(btn_cal);
    lv_label_set_text(cal_lbl, LV_SYMBOL_EDIT "  Calibrate");
    lv_obj_set_style_text_font(cal_lbl, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_color(cal_lbl, UI_COLOR_TEXT, 0);
    lv_obj_center(cal_lbl);

    lv_obj_t *btn_save = lv_btn_create(_root);
    lv_obj_set_pos(btn_save, UI_CONTENT_W - 12 - 200, 298);
    lv_obj_set_size(btn_save, 200, 42);
    ui_style_accent_btn(btn_save);
    lv_obj_add_event_cb(btn_save, _save_event_cb, LV_EVENT_CLICKED, this);

    lv_obj_t *btn_lbl = lv_label_create(btn_save);
    lv_label_set_text(btn_lbl, LV_SYMBOL_SAVE "  Save");
    lv_obj_set_style_text_font(btn_lbl, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_color(btn_lbl, lv_color_white(), 0);
    lv_obj_center(btn_lbl);
}

// ─────────────────────────────────────────────────────────────
lv_obj_t *ScreenConfigWiFi::_makeField(lv_obj_t *parent,
                                        const char *label_text,
                                        bool password) {
    lv_obj_t *card = lv_obj_create(parent);
    lv_obj_set_width(card, lv_pct(100));
    lv_obj_set_height(card, LV_SIZE_CONTENT);
    ui_style_card(card, 6);
    lv_obj_set_style_pad_top(card, 6, 0);
    lv_obj_set_style_pad_bottom(card, 6, 0);
    lv_obj_set_style_pad_left(card, 10, 0);
    lv_obj_set_style_pad_right(card, 10, 0);
    lv_obj_set_flex_flow(card, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(card, 3, 0);

    lv_obj_t *lbl = lv_label_create(card);
    lv_label_set_text(lbl, label_text);
    lv_obj_set_style_text_font(lbl, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(lbl, UI_COLOR_MUTED, 0);

    lv_obj_t *ta = lv_textarea_create(card);
    lv_obj_set_width(ta, lv_pct(100));
    lv_obj_set_height(ta, 32);
    lv_textarea_set_one_line(ta, true);
    lv_textarea_set_password_mode(ta, password);
    lv_textarea_set_placeholder_text(ta, password ? "Enter password" : "Enter SSID");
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
void ScreenConfigWiFi::loadValues(const char *ssid, const char *pass) {
    if (_ta_ssid) lv_textarea_set_text(_ta_ssid, ssid);
    if (_ta_pass) lv_textarea_set_text(_ta_pass, pass);
}

// ── Event: textarea focused → show keyboard ──────────────────
void ScreenConfigWiFi::_ta_event_cb(lv_event_t *e) {
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t *ta = lv_event_get_target_obj(e);
    auto *self = (ScreenConfigWiFi *)lv_event_get_user_data(e);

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
        lv_obj_set_height(self->_scroll, SCROLL_FULL_H);
    }
}

// ── Event: keyboard ──────────────────────────────────────────
void ScreenConfigWiFi::_kb_event_cb(lv_event_t *e) {
    auto *self = (ScreenConfigWiFi *)lv_event_get_user_data(e);
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_READY || code == LV_EVENT_CANCEL) {
        lv_obj_add_flag(self->_kb, LV_OBJ_FLAG_HIDDEN);
        lv_obj_set_height(self->_scroll, SCROLL_FULL_H);
    }
}

// ── Event: calibrate button ───────────────────────────────────
void ScreenConfigWiFi::_cal_event_cb(lv_event_t *e) {
    if (lv_event_get_code(e) != LV_EVENT_CLICKED) return;
    auto *self = (ScreenConfigWiFi *)lv_event_get_user_data(e);
    if (self->_cal_cb) self->_cal_cb();
}

// ── Event: firmware upgrade button ────────────────────────────
void ScreenConfigWiFi::_upgrade_event_cb(lv_event_t *e) {
    if (lv_event_get_code(e) != LV_EVENT_CLICKED) return;
    auto *self = (ScreenConfigWiFi *)lv_event_get_user_data(e);
    if (self->_upgrade_cb) self->_upgrade_cb();
}

// ── Update status label from any context (call with LV_LOCK) ──
void ScreenConfigWiFi::setStatusText(const char *text, lv_color_t color) {
    if (_lbl_status) {
        lv_label_set_text(_lbl_status, text);
        lv_obj_set_style_text_color(_lbl_status, color, 0);
    }
}

// ── Update progress overlay (outside scroll area) ──────────────
void ScreenConfigWiFi::setProgress(const char *text, lv_color_t color) {
    if (!_lbl_progress) return;
    if (text && text[0]) {
        lv_label_set_text(_lbl_progress, text);
        lv_obj_set_style_text_color(_lbl_progress, color, 0);
        lv_obj_clear_flag(_lbl_progress, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(_lbl_progress, LV_OBJ_FLAG_HIDDEN);
    }
}

// ── Event: save button ────────────────────────────────────────
void ScreenConfigWiFi::_save_event_cb(lv_event_t *e) {
    lv_event_code_t code = lv_event_get_code(e);
    if (code != LV_EVENT_CLICKED) return;
    auto *self = (ScreenConfigWiFi *)lv_event_get_user_data(e);

    // Persist WiFi to NVS
    Preferences prefs;
    prefs.begin("bambu_mon", false);
    prefs.putString("wifi_ssid", lv_textarea_get_text(self->_ta_ssid));
    prefs.putString("wifi_pass", lv_textarea_get_text(self->_ta_pass));
    prefs.end();

    lv_label_set_text(self->_lbl_status, LV_SYMBOL_OK "  WiFi saved!");
    lv_obj_set_style_text_color(self->_lbl_status, UI_COLOR_ACCENT, 0);

    if (self->_save_cb) self->_save_cb();
}
