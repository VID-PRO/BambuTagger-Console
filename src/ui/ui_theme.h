#pragma once
/**
 * ui_theme.h — shared SpoolBuddy-style theme constants for the ViewBuddy display
 *
 * Palette and layout mirror the SpoolBuddy 800x480 UI:
 *   header 40px (brand + centered title + status icons)
 *   content 348px (#1A1A1A)
 *   status strip 26px (#2D2D2D, green LED + status text)
 *   bottom nav 48px (icon over label, active tab green on #1A1A1A)
 */
#include <lvgl.h>
#include "../config.h"
#include "../bambu/bambu_client.h"

#define UI_COLOR_BG          lv_color_hex(0x1A1A1A)
#define UI_COLOR_BAR         lv_color_hex(0x2D2D2D)
#define UI_COLOR_BORDER      lv_color_hex(0x3D3D3D)
#define UI_COLOR_TEXT        lv_color_hex(0xF5F5F5)
#define UI_COLOR_MUTED       lv_color_hex(0xA0A0A0)
#define UI_COLOR_DIM         lv_color_hex(0x808080)
#define UI_COLOR_ACCENT      lv_color_hex(0x00C64D)
#define UI_COLOR_ACCENT_DARK lv_color_hex(0x00AE42)
#define UI_COLOR_ACCENT_BG   lv_color_hex(0x14361F)
#define UI_COLOR_CARD_INNER  lv_color_hex(0x1A1A1A)
#define UI_COLOR_AMBER       lv_color_hex(0xE0A030)
#define UI_COLOR_RED         lv_color_hex(0xF44336)
#define UI_COLOR_RED_SOFT    lv_color_hex(0xFF8888)
#define UI_COLOR_RED_BG      lv_color_hex(0x3A1A1A)

#define UI_HEADER_H   40
#define UI_STATUS_H   26
#define UI_NAV_H      48
#define UI_GAP        6
#define UI_CONTENT_Y  (UI_HEADER_H + UI_GAP)
#define UI_CONTENT_W  LCD_WIDTH
#define UI_CONTENT_H  (LCD_HEIGHT - UI_HEADER_H - UI_STATUS_H - UI_NAV_H - (UI_GAP * 3))
#define UI_STATUS_Y   (UI_CONTENT_Y + UI_CONTENT_H + UI_GAP)
#define UI_NAV_Y      (UI_STATUS_Y + UI_STATUS_H + UI_GAP)

static inline lv_color_t ui_state_color(PrintState st) {
    switch (st) {
        case PrintState::RUNNING:
        case PrintState::PREPARE:
        case PrintState::FINISH:
            return UI_COLOR_ACCENT;
        case PrintState::PAUSE:
            return UI_COLOR_AMBER;
        case PrintState::FAILED:
            return UI_COLOR_RED;
        default:
            return UI_COLOR_MUTED;
    }
}

static inline void ui_style_card(lv_obj_t *obj, int radius = 6) {
    lv_obj_set_style_bg_color(obj, UI_COLOR_BAR, 0);
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(obj, UI_COLOR_BORDER, 0);
    lv_obj_set_style_border_width(obj, 1, 0);
    lv_obj_set_style_border_opa(obj, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(obj, radius, 0);
    lv_obj_set_style_shadow_width(obj, 0, 0);
    lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
}

static inline void ui_style_accent_btn(lv_obj_t *btn) {
    lv_obj_set_style_bg_color(btn, UI_COLOR_ACCENT_DARK, 0);
    lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(btn, UI_COLOR_ACCENT, 0);
    lv_obj_set_style_border_width(btn, 1, 0);
    lv_obj_set_style_radius(btn, 6, 0);
    lv_obj_set_style_shadow_width(btn, 0, 0);
    lv_obj_set_style_pad_all(btn, 0, 0);
    lv_obj_clear_flag(btn, LV_OBJ_FLAG_SCROLLABLE);
}

static inline void ui_style_ghost_btn(lv_obj_t *btn) {
    lv_obj_set_style_bg_color(btn, UI_COLOR_BAR, 0);
    lv_obj_set_style_bg_opa(btn, LV_OPA_COVER, 0);
    lv_obj_set_style_border_color(btn, UI_COLOR_BORDER, 0);
    lv_obj_set_style_border_width(btn, 1, 0);
    lv_obj_set_style_radius(btn, 6, 0);
    lv_obj_set_style_shadow_width(btn, 0, 0);
    lv_obj_set_style_pad_all(btn, 0, 0);
    lv_obj_clear_flag(btn, LV_OBJ_FLAG_SCROLLABLE);
}
