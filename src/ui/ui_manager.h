#pragma once
/**
 * ui_manager.h — SpoolBuddy-style shell for the ViewBuddy display (800 x 480)
 *
 * Layout (mirrors BambuTagger-SpoolBuddy):
 *   Header   40px  (#2D2D2D) wordmark | centered title | WiFi + printer icons
 *   Content 348px  (#1A1A1A) active screen (Overview, Printer, Config)
 *   Status   26px  (#2D2D2D) green LED + status text
 *   Nav      48px  (#2D2D2D) Status / Printer / WiFi tabs
 *
 * Active tab: green icon/label on #1A1A1A; inactive: grey on #2D2D2D.
 */
#include <lvgl.h>
#include "../bambu/bambu_client.h"
#include "../config.h"
#include "screen_overview.h"
#include "screen_status.h"
#include "screen_config_wifi.h"
#include "screen_config_printer.h"
#include <functional>

enum class ActiveScreen {
    OVERVIEW,
    PRINTER_0, PRINTER_1, PRINTER_2, PRINTER_3,
    CONFIG_WIFI, CONFIG_PRINTER
};

class UIManager {
public:
    void init();

    /** Switch the main content area to screen s. */
    void showScreen(ActiveScreen s);

    /** Show overview grid (recalculates layout from num printers). */
    void showOverview();

    /** Show full-screen detail for printer idx (0..MAX_PRINTERS-1). */
    void showPrinter(int idx);

    /** Set the number of configured printers (1..4). */
    void setNumPrinters(int n);

    /** Route status update to the correct printer's overview card + detail screen. */
    void updateStatus(int idx, const PrinterStatus &s);

    /** Push a decoded thumbnail to a specific printer's detail screen. */
    void setThumbnail(int idx, const lv_img_dsc_t *dsc);

    /** WiFi indicator: green=connected, amber=connecting, grey=down. */
    void setConnecting(bool connecting);

    /** MQTT/printer indicator: green=at least one connected, grey=all down. */
    void setMqttConnected(bool connected);

    /** Wire up callbacks. */
    void onCalibrateWiFi(std::function<void()> cb) {
        _screen_config_wifi.onCalibrate(cb);
    }
    void onUpgradeWiFi(std::function<void()> cb) {
        _screen_config_wifi.onUpgrade(cb);
    }
    void onSaveConnectPrinter(std::function<void()> cb) {
        _screen_config_printer.onSaveConnect(cb);
    }

    ScreenStatus &statusScreen(int idx) { return _screen_status[idx]; }
    ScreenConfigWiFi &configWifiScreen() { return _screen_config_wifi; }
    ScreenConfigPrinter &configPrinterScreen() { return _screen_config_printer; }
    ScreenOverview &overviewScreen() { return _screen_overview; }

private:
    static void _nav_btn_cb(lv_event_t *e);
    void _applyNav(int tab);
    void _refreshStatusBar();

    lv_obj_t    *_header        = nullptr;
    lv_obj_t    *_content       = nullptr;
    lv_obj_t    *_status_bar    = nullptr;
    lv_obj_t    *_status_led    = nullptr;
    lv_obj_t    *_lbl_status    = nullptr;
    lv_obj_t    *_ic_wifi       = nullptr;
    lv_obj_t    *_ic_mqtt       = nullptr;
    lv_obj_t    *_nav_btns[3]   = {};
    lv_obj_t    *_nav_icons[3]  = {};
    lv_obj_t    *_nav_labels[3] = {};
    bool         _wifi_ok       = false;
    bool         _mqtt_ok       = false;
    ActiveScreen _active        = ActiveScreen::OVERVIEW;
    int          _active_printer = 0;
    int          _num_printers   = 1;

    ScreenStatus        _screen_status[MAX_PRINTERS];
    ScreenOverview      _screen_overview;
    ScreenConfigWiFi    _screen_config_wifi;
    ScreenConfigPrinter _screen_config_printer;
};
