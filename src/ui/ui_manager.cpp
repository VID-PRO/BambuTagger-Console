#include "ui_manager.h"
#include "ui_theme.h"
#include "logo_wordmark.h"
#include <string.h>

// ─────────────────────────────────────────────────────────────
void UIManager::init() {
    lv_display_t *disp = lv_display_get_default();
    lv_theme_t *theme = lv_theme_default_init(
        disp,
        UI_COLOR_ACCENT,
        UI_COLOR_ACCENT_DARK,
        true,
        &lv_font_montserrat_16);
    lv_display_set_theme(disp, theme);

    lv_obj_t *scr = lv_scr_act();
    lv_obj_set_style_bg_color(scr, UI_COLOR_BG, 0);
    lv_obj_set_style_bg_opa(scr, LV_OPA_COVER, 0);
    lv_obj_clear_flag(scr, LV_OBJ_FLAG_SCROLLABLE);

    // ── Header bar (40 px) ────────────────────────────────────
    _header = lv_obj_create(scr);
    lv_obj_set_size(_header, LCD_WIDTH, UI_HEADER_H);
    lv_obj_set_pos(_header, 0, 0);
    lv_obj_set_style_bg_color(_header, UI_COLOR_BAR, 0);
    lv_obj_set_style_bg_opa(_header, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(_header, 0, 0);
    lv_obj_set_style_radius(_header, 0, 0);
    lv_obj_set_style_pad_all(_header, 0, 0);
    lv_obj_set_style_shadow_width(_header, 0, 0);
    lv_obj_clear_flag(_header, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(_header, LV_OBJ_FLAG_CLICKABLE);

    lv_obj_t *logo = lv_img_create(_header);
    lv_img_set_src(logo, &logo_wordmark);
    lv_obj_set_pos(logo, 8, 8);

    lv_obj_t *title = lv_label_create(_header);
    lv_label_set_text(title, "BambuTagger ViewBuddy");
    lv_obj_set_style_text_font(title, &lv_font_montserrat_16, 0);
    lv_obj_set_style_text_color(title, UI_COLOR_TEXT, 0);
    lv_obj_set_style_text_align(title, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_pos(title, 130, 10);
    lv_obj_set_size(title, 548, 20);

    _ic_wifi = lv_label_create(_header);
    lv_label_set_text(_ic_wifi, LV_SYMBOL_WIFI);
    lv_obj_set_style_text_font(_ic_wifi, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(_ic_wifi, UI_COLOR_AMBER, 0);
    lv_obj_set_style_text_align(_ic_wifi, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_pos(_ic_wifi, 724, 8);
    lv_obj_set_size(_ic_wifi, 28, 24);

    _ic_mqtt = lv_label_create(_header);
    lv_label_set_text(_ic_mqtt, LV_SYMBOL_EYE_CLOSE);
    lv_obj_set_style_text_font(_ic_mqtt, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(_ic_mqtt, UI_COLOR_DIM, 0);
    lv_obj_set_style_text_align(_ic_mqtt, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_pos(_ic_mqtt, 762, 8);
    lv_obj_set_size(_ic_mqtt, 28, 24);

    // ── Content slot (348 px) ─────────────────────────────────
    _content = lv_obj_create(scr);
    lv_obj_set_size(_content, UI_CONTENT_W, UI_CONTENT_H);
    lv_obj_set_pos(_content, 0, UI_CONTENT_Y);
    lv_obj_set_style_bg_color(_content, UI_COLOR_BG, 0);
    lv_obj_set_style_bg_opa(_content, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(_content, 0, 0);
    lv_obj_set_style_pad_all(_content, 0, 0);
    lv_obj_clear_flag(_content, LV_OBJ_FLAG_SCROLLABLE);

    // ── Status strip (26 px) ──────────────────────────────────
    _status_bar = lv_obj_create(scr);
    lv_obj_set_size(_status_bar, LCD_WIDTH, UI_STATUS_H);
    lv_obj_set_pos(_status_bar, 0, UI_STATUS_Y);
    lv_obj_set_style_bg_color(_status_bar, UI_COLOR_BAR, 0);
    lv_obj_set_style_bg_opa(_status_bar, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(_status_bar, UI_COLOR_BORDER, 0);
    lv_obj_set_style_border_width(_status_bar, 1, 0);
    lv_obj_set_style_border_opa(_status_bar, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(_status_bar, 0, 0);
    lv_obj_set_style_pad_all(_status_bar, 0, 0);
    lv_obj_clear_flag(_status_bar, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(_status_bar, LV_OBJ_FLAG_CLICKABLE);

    _status_led = lv_obj_create(_status_bar);
    lv_obj_set_size(_status_led, 8, 8);
    lv_obj_set_style_radius(_status_led, 4, 0);
    lv_obj_set_style_bg_color(_status_led, UI_COLOR_AMBER, 0);
    lv_obj_set_style_bg_opa(_status_led, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(_status_led, 0, 0);
    lv_obj_set_style_pad_all(_status_led, 0, 0);
    lv_obj_clear_flag(_status_led, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(_status_led, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_align(_status_led, LV_ALIGN_LEFT_MID, 10, 0);

    _lbl_status = lv_label_create(_status_bar);
    lv_label_set_text(_lbl_status, "System Ready");
    lv_obj_set_style_text_font(_lbl_status, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(_lbl_status, UI_COLOR_ACCENT, 0);
    lv_obj_set_style_text_align(_lbl_status, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_pad_left(_lbl_status, 26, 0);
    lv_obj_set_style_pad_right(_lbl_status, 26, 0);
    lv_label_set_long_mode(_lbl_status, LV_LABEL_LONG_SCROLL_CIRCULAR);
    lv_obj_set_size(_lbl_status, LCD_WIDTH, UI_STATUS_H - 2);
    lv_obj_set_pos(_lbl_status, 0, 0);

    // ── Bottom navigation (48 px) ─────────────────────────────
    lv_obj_t *nav = lv_obj_create(scr);
    lv_obj_set_size(nav, LCD_WIDTH, UI_NAV_H);
    lv_obj_set_pos(nav, 0, UI_NAV_Y);
    lv_obj_set_style_bg_color(nav, UI_COLOR_BAR, 0);
    lv_obj_set_style_bg_opa(nav, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(nav, 0, 0);
    lv_obj_set_style_radius(nav, 0, 0);
    lv_obj_set_style_pad_all(nav, 0, 0);
    lv_obj_clear_flag(nav, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_flex_flow(nav, LV_FLEX_FLOW_ROW);

    const char *nav_symbols[3] = {
        LV_SYMBOL_HOME, LV_SYMBOL_SETTINGS, LV_SYMBOL_WIFI
    };
    const char *nav_text[3] = { "Status", "Printer", "WiFi" };

    for (int i = 0; i < 3; i++) {
        lv_obj_t *btn = lv_btn_create(nav);
        lv_obj_set_height(btn, UI_NAV_H);
        lv_obj_set_flex_grow(btn, 1);
        lv_obj_set_style_bg_color(btn, UI_COLOR_BAR, 0);
        lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
        lv_obj_set_style_border_width(btn, 0, 0);
        lv_obj_set_style_radius(btn, 0, 0);
        lv_obj_set_style_shadow_width(btn, 0, 0);
        lv_obj_set_style_pad_all(btn, 0, 0);
        lv_obj_clear_flag(btn, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_flex_flow(btn, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_flex_align(btn, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_style_pad_row(btn, 1, 0);
        lv_obj_add_event_cb(btn, _nav_btn_cb, LV_EVENT_CLICKED, this);

        lv_obj_t *ic = lv_label_create(btn);
        lv_label_set_text(ic, nav_symbols[i]);
        lv_obj_set_style_text_font(ic, &lv_font_montserrat_24, 0);
        lv_obj_set_style_text_color(ic, UI_COLOR_DIM, 0);

        lv_obj_t *lbl = lv_label_create(btn);
        lv_label_set_text(lbl, nav_text[i]);
        lv_obj_set_style_text_font(lbl, &lv_font_montserrat_12, 0);
        lv_obj_set_style_text_color(lbl, UI_COLOR_DIM, 0);
        lv_obj_set_style_text_align(lbl, LV_TEXT_ALIGN_CENTER, 0);
        lv_obj_set_width(lbl, lv_pct(100));

        _nav_btns[i] = btn;
        _nav_icons[i] = ic;
        _nav_labels[i] = lbl;
    }

    // ── Create screens inside the content slot ────────────────
    _screen_overview.create(_content);
    for (int i = 0; i < MAX_PRINTERS; i++) {
        _screen_status[i].create(_content);
    }
    _screen_config_printer.create(_content);
    _screen_config_wifi.create(_content);

    _screen_overview.onPrinterTap([this](int idx) {
        showPrinter(idx);
    });

    for (int i = 0; i < MAX_PRINTERS; i++) {
        _screen_status[i].onBack([this]() {
            showOverview();
        });
    }

    _refreshStatusBar();
    showOverview();
}

// ─────────────────────────────────────────────────────────────
void UIManager::_applyNav(int tab) {
    for (int i = 0; i < 3; i++) {
        bool act = (i == tab);
        lv_color_t c = act ? UI_COLOR_ACCENT : UI_COLOR_DIM;
        lv_obj_set_style_bg_color(_nav_btns[i], act ? UI_COLOR_BG : UI_COLOR_BAR, 0);
        lv_obj_set_style_text_color(_nav_icons[i], c, 0);
        lv_obj_set_style_text_color(_nav_labels[i], c, 0);
    }
}

// ─────────────────────────────────────────────────────────────
void UIManager::_refreshStatusBar() {
    if (!_lbl_status || !_status_led || !_ic_wifi || !_ic_mqtt) return;

    lv_color_t status_color;
    lv_color_t led_color;
    const char *text;

    if (!_wifi_ok) {
        status_color = UI_COLOR_AMBER;
        led_color    = UI_COLOR_AMBER;
        text         = "Connecting to WiFi...";
    } else if (!_mqtt_ok) {
        status_color = UI_COLOR_AMBER;
        led_color    = UI_COLOR_AMBER;
        text         = "Waiting for printer...";
    } else {
        status_color = UI_COLOR_ACCENT;
        led_color    = UI_COLOR_ACCENT_DARK;
        text         = "System Ready";
    }

    lv_label_set_text(_lbl_status, text);
    lv_obj_set_style_text_color(_lbl_status, status_color, 0);
    lv_obj_set_style_bg_color(_status_led, led_color, 0);

    lv_obj_set_style_text_color(_ic_wifi, _wifi_ok ? UI_COLOR_ACCENT : UI_COLOR_AMBER, 0);
    lv_obj_set_style_text_color(_ic_mqtt, _mqtt_ok ? UI_COLOR_ACCENT : UI_COLOR_DIM, 0);
    lv_label_set_text(_ic_mqtt, _mqtt_ok ? LV_SYMBOL_EYE_OPEN : LV_SYMBOL_EYE_CLOSE);
}

// ─────────────────────────────────────────────────────────────
void UIManager::showScreen(ActiveScreen s) {
    _active = s;

    lv_obj_add_flag(_screen_overview.root(), LV_OBJ_FLAG_HIDDEN);
    for (int i = 0; i < MAX_PRINTERS; i++) {
        lv_obj_add_flag(_screen_status[i].root(), LV_OBJ_FLAG_HIDDEN);
    }
    lv_obj_add_flag(_screen_config_printer.root(), LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(_screen_config_wifi.root(), LV_OBJ_FLAG_HIDDEN);

    switch (s) {
        case ActiveScreen::OVERVIEW:
            _screen_overview.setNumPrinters(_num_printers);
            lv_obj_clear_flag(_screen_overview.root(), LV_OBJ_FLAG_HIDDEN);
            _applyNav(0);
            break;

        case ActiveScreen::PRINTER_0:
        case ActiveScreen::PRINTER_1:
        case ActiveScreen::PRINTER_2:
        case ActiveScreen::PRINTER_3: {
            int pi = (int)s - (int)ActiveScreen::PRINTER_0;
            if (pi >= 0 && pi < MAX_PRINTERS) {
                _active_printer = pi;
                _screen_status[pi].setShowBack(_num_printers > 1);
                lv_obj_clear_flag(_screen_status[pi].root(), LV_OBJ_FLAG_HIDDEN);
            }
            _applyNav(0);
            break;
        }

        case ActiveScreen::CONFIG_WIFI:
            lv_obj_clear_flag(_screen_config_wifi.root(), LV_OBJ_FLAG_HIDDEN);
            _applyNav(2);
            break;

        case ActiveScreen::CONFIG_PRINTER:
            lv_obj_clear_flag(_screen_config_printer.root(), LV_OBJ_FLAG_HIDDEN);
            _applyNav(1);
            break;
    }
}

// ─────────────────────────────────────────────────────────────
void UIManager::showOverview() {
    if (_num_printers == 1) {
        showPrinter(0);
        return;
    }
    showScreen(ActiveScreen::OVERVIEW);
}

void UIManager::showPrinter(int idx) {
    if (idx < 0 || idx >= MAX_PRINTERS) return;
    ActiveScreen s = (ActiveScreen)((int)ActiveScreen::PRINTER_0 + idx);
    showScreen(s);
}

// ─────────────────────────────────────────────────────────────
void UIManager::setNumPrinters(int n) {
    _num_printers = n;
    _screen_overview.setNumPrinters(n);
    if (n > 1) showOverview();
}

// ─────────────────────────────────────────────────────────────
void UIManager::updateStatus(int idx, const PrinterStatus &s) {
    if (idx < 0 || idx >= MAX_PRINTERS) return;
    _screen_overview.updateCard(idx, s);
    _screen_status[idx].update(s);
}

// ─────────────────────────────────────────────────────────────
void UIManager::setThumbnail(int idx, const lv_img_dsc_t *dsc) {
    if (idx >= 0 && idx < MAX_PRINTERS) {
        _screen_status[idx].setThumbnail(dsc);
    }
}

// ─────────────────────────────────────────────────────────────
void UIManager::setConnecting(bool connecting) {
    _wifi_ok = !connecting;
    _refreshStatusBar();
}

void UIManager::setMqttConnected(bool connected) {
    _mqtt_ok = connected;
    _refreshStatusBar();
}

// ── Bottom nav button click ───────────────────────────────────
void UIManager::_nav_btn_cb(lv_event_t *e) {
    auto *self = (UIManager *)lv_event_get_user_data(e);
    lv_obj_t *btn = lv_event_get_target_obj(e);

    if (btn == self->_nav_btns[0]) {
        self->showOverview();
    } else if (btn == self->_nav_btns[1]) {
        self->showScreen(ActiveScreen::CONFIG_PRINTER);
    } else if (btn == self->_nav_btns[2]) {
        self->showScreen(ActiveScreen::CONFIG_WIFI);
    }
}
