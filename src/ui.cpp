#include <Preferences.h>
#include <Arduino.h>
#include <lvgl.h>
#include <math.h>
#include <stdarg.h>
#include <stdint.h>
#include <time.h>

#include "ui.h"
#include "backlight.h"
#include "weather_logic.h"
#include "meteo_history.h"
#include "solar_times.h"
#include "data_source.h"
#include "moon_phase.h"
#include "firmware_diagnostics.h"

extern "C" {
LV_FONT_DECLARE(sv_latin_18);
LV_FONT_DECLARE(sv_latin_22);
LV_FONT_DECLARE(sv_latin_24);
LV_FONT_DECLARE(sv_latin_32);
LV_FONT_DECLARE(sv_latin_48);
}

namespace svmale
{
    constexpr int W = 1024;
    constexpr int H = 600;
    constexpr int TOP = 56;
    constexpr int NAV = 144;
    constexpr int NAV_ITEMS = 7;
    constexpr int CONTENT_X = 144;
    constexpr int CONTENT_Y = 56;
    constexpr int CONTENT_W = 880;
    constexpr int CONTENT_H = 544;
    constexpr int HOME_W = 706;
    constexpr int RIGHT_X = 850;
    constexpr int RIGHT_W = 174;
    constexpr int DRAWER_HANDLE_W = 36;

    constexpr uint32_t COLOR_BG = 0x071018;
    constexpr uint32_t COLOR_PANEL = 0x0D1B24;
    constexpr uint32_t COLOR_TOP = 0x0C2737;
    constexpr uint32_t COLOR_BORDER = 0x31414C;
    constexpr uint32_t COLOR_TEXT = 0xF5F8FA;
    constexpr uint32_t COLOR_MUTED = 0x66747D;
    constexpr uint32_t COLOR_ACTIVE = 0x103A55;
    constexpr uint32_t COLOR_ONLINE = 0x31C76A;
    constexpr uint32_t COLOR_TEST_DATA = 0xF2A03D;
    constexpr uint32_t COLOR_GUST = 0xE5484D;
    constexpr uint32_t COLOR_TWS = 0x4FA8E8;

    // NIGHT palette B (candidate values for hardware evaluation).
    constexpr uint32_t NIGHT_BG = 0x060000;
    constexpr uint32_t NIGHT_PANEL = 0x100202;
    constexpr uint32_t NIGHT_TOP = 0x170303;
    constexpr uint32_t NIGHT_BORDER = 0x421010;
    constexpr uint32_t NIGHT_TEXT = 0xC84432;
    constexpr uint32_t NIGHT_MUTED = 0x7E2A22;
    constexpr uint32_t NIGHT_ACTIVE = 0x58100C;
    constexpr uint32_t NIGHT_ONLINE = 0xAA3E2E;
    constexpr uint32_t NIGHT_OFFLINE = 0x421010;
    constexpr uint32_t NIGHT_GUST = 0xE8503A;
    constexpr uint32_t NIGHT_TWS = 0x8A2E24;

    enum PageId
    {
        PAGE_HOME = 0,
        PAGE_MOTOR,
        PAGE_TANKS,
        PAGE_WEATHER,
        PAGE_GRAPHS,
        PAGE_ALARMS,
        PAGE_SETUP
    };

    struct ThemePair
    {
        uint32_t day;
        uint32_t night;
    };

    // Colors outside this table (TESTDATEN orange, alarm and warning colors) are theme-independent.
    static const ThemePair THEME_MAP[] = {
        {COLOR_BG, NIGHT_BG},         {COLOR_PANEL, NIGHT_PANEL},   {COLOR_TOP, NIGHT_TOP},
        {COLOR_BORDER, NIGHT_BORDER}, {COLOR_TEXT, NIGHT_TEXT},     {COLOR_MUTED, NIGHT_MUTED},
        {COLOR_ACTIVE, NIGHT_ACTIVE}, {COLOR_ONLINE, NIGHT_ONLINE}, {COLOR_GUST, NIGHT_GUST}, {COLOR_TWS, NIGHT_TWS}};

    static bool night_theme = false;
    static bool theme_locked_day = false;
    enum class DisplayMode
    {
        Day,
        Night,
        Auto
    };
    static DisplayMode display_mode = DisplayMode::Day;
    static lv_obj_t *themeButtons[3] = {nullptr, nullptr, nullptr};

    static uint32_t theme(uint32_t day_color)
    {
        if (!night_theme || theme_locked_day)
            return day_color;
        for (const ThemePair &pair : THEME_MAP)
        {
            if (pair.day == day_color)
                return pair.night;
        }
        return day_color;
    }

    static lv_color_t themed(uint32_t day_color)
    {
        return lv_color_hex(theme(day_color));
    }

    static lv_color_t themed_offline()
    {
        return lv_color_hex(night_theme ? NIGHT_OFFLINE : COLOR_MUTED);
    }

    static Model m;
    static lv_obj_t *screen = nullptr;
    static lv_obj_t *mainc = nullptr;
    static lv_obj_t *rightc = nullptr;
    static lv_obj_t *menu = nullptr;
    static lv_obj_t *alarmc = nullptr;
    static lv_obj_t *dateL = nullptr;
    static lv_obj_t *utcTimeL = nullptr;
    static lv_obj_t *localTimeL = nullptr;
    static lv_obj_t *localTimePrefixL = nullptr;
    static lv_obj_t *testDataL = nullptr;
    static lv_obj_t *gpsStatusIcon = nullptr;
    static lv_obj_t *n2kStatusL = nullptr;
    static lv_obj_t *halmetStatusRing = nullptr;
    static lv_obj_t *halmetStatusLines[4] = {nullptr, nullptr, nullptr, nullptr};
    static lv_obj_t *latL = nullptr;
    static lv_obj_t *lonL = nullptr;
    static lv_obj_t *homeGpsHintL = nullptr;
    static char homeGpsLat[sizeof(m.lat)] = {};
    static char homeGpsLon[sizeof(m.lon)] = {};
    static uint32_t homeGpsUpdatedMs = 0;
    static bool homeGpsUpdated = false;
    static int homeGpsSeconds = -1;
    static lv_obj_t *drawerToggle = nullptr;
    static lv_obj_t *drawerToggleLabel = nullptr;
    static lv_obj_t *rightValueL[4] = {nullptr, nullptr, nullptr, nullptr};
    static lv_obj_t *rightValueSubL[4] = {nullptr, nullptr, nullptr, nullptr};
    static lv_obj_t *depthTile = nullptr;
    static lv_obj_t *depthNameL = nullptr;
    static lv_obj_t *motorRpmHoursL = nullptr;
    static lv_obj_t *motorHoursL = nullptr;
static double motor_hours_value();
    static lv_obj_t *motorScale = nullptr;
    static lv_obj_t *motorNeedle = nullptr;
    static constexpr float RPM_MAX = 4000.0f;
    struct TankView
    {
        static constexpr int MAX_COLS = 32;
        int cols = 24, w = 144, h = 274;
        lv_obj_t *col[MAX_COLS] = {};
        lv_obj_t *pct = nullptr;
        lv_obj_t *liters = nullptr;
    };
    static TankView motorTank, waterTank, tanksDiesel;
    static constexpr int TANK_WAVE_AMP = 5;
    static constexpr int TANK_BORDER = 2;
    static constexpr int TANK_CAPACITY_L = 150;

    static void reset_tank(TankView &t)
    {
        for (int i = 0; i < TankView::MAX_COLS; ++i)
            t.col[i] = nullptr;
        t.pct = nullptr;
        t.liters = nullptr;
    }
    static lv_obj_t *graphBody = nullptr;
    // Rendered chart points; the raw history lives in meteo_history.
    static constexpr int GRAPH_POINTS = 240;
    // Render workspace: one field of the selected period (oldest -> newest), copied under the history lock.
    static int16_t graphSnap[METEO_PERIOD_MAX_MIN];
    static int16_t graphSnap2[METEO_PERIOD_MAX_MIN]; // BOE series of the TWS tab
    static lv_chart_series_t *graphSeries2 = nullptr;
    static lv_obj_t *graphGustL = nullptr;
    struct WxView
    {
        lv_obj_t *main, *pL, *dL, *tL, *hL, *primL, *obsL[3], *footL;
    };
    static WxView wxv = {};
    struct EnvironmentView
    {
        lv_obj_t *sea[3] = {};
        lv_obj_t *trend = nullptr;
        lv_obj_t *status = nullptr;
        lv_obj_t *roll = nullptr;
        lv_obj_t *ship[7] = {};
        lv_point_precise_t points[7][11] = {};
        bool roll_valid = false;
        float displayed_roll = 0.0f;
        float target_roll = 0.0f;
        lv_obj_t *sunrise = nullptr;
        lv_obj_t *sunset = nullptr;
        lv_obj_t *moon = nullptr;
        lv_obj_t *moon_disc = nullptr;
        int moon_phase = -1;
    };
    static EnvironmentView environment;
    static void environment_refresh();
    static void environment_roll_animation(void *, int32_t value);
    static int graphSel = 0;
    static lv_obj_t *graphChart = nullptr;
    static lv_chart_series_t *graphSeries = nullptr;
    static lv_obj_t *graphNameL = nullptr;
    static lv_obj_t *graphValueL = nullptr;
    static lv_obj_t *graphYTitleL = nullptr;
    static lv_obj_t *graphXTitleL = nullptr;
    // UI-only time-range selection; does not affect history or sampling.
    static int graphRangeSel = 0;
    static lv_obj_t *graphXBtn = nullptr;
    static lv_obj_t *graphRangePopup = nullptr;
    static lv_obj_t *graphRangeBtns[4] = {nullptr, nullptr, nullptr, nullptr};
    static constexpr int GRAPH_CHART_Y = 80;
    static constexpr int GRAPH_CHART_H = 284;
    static lv_obj_t *graphYLab[8] = {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr};
    static lv_obj_t *graphXLab[5] = {nullptr, nullptr, nullptr, nullptr, nullptr};
    static int graphNy = 0;
    static int graphNx = 0;
    static lv_obj_t *graphTabs[5] = {nullptr, nullptr, nullptr, nullptr, nullptr};
    static lv_obj_t *alarmBody = nullptr;
    static lv_obj_t *settingsBody = nullptr;
    static lv_obj_t *diagnosticsL = nullptr;
    static lv_obj_t *firmwareDiagnosticsL = nullptr;
    static void diagnostics_refresh()
    {
        if (!diagnosticsL || !firmwareDiagnosticsL) return;
        char text[400];
        if (!simulation_enabled())
        {
            snprintf(text,sizeof(text),"HALMET: %s\nNMEA 2000: %s\nGPS: %s",
                     m.halmet?"ONLINE":"OFFLINE",m.n2k?"ONLINE":"OFFLINE",m.gps?"VERFÜGBAR":"NICHT VERFÜGBAR");
            lv_label_set_text(diagnosticsL,text);
        }
        format_firmware_diagnostics(m,text,sizeof(text));
        lv_label_set_text(firmwareDiagnosticsL,text);
    }
    static lv_obj_t *navButtons[NAV_ITEMS] = {
        nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr};
    static bool menu_open = true;
    static bool right_open = true;
    static int current_page = PAGE_HOME;
    static int calibration_page = -1;
    static void calibration_refresh();
    static void calibration_clear_widgets();
    static void calibration_leave()
    {
        if (!simulation_enabled() && calibration_page >= 0)
            leave_calibration_page();
        calibration_page = -1;
        calibration_clear_widgets();
    }
    static const char *remote_command_text()
    {
        const auto status = command_status();
        if (status.state==CommandState::Success || status.state==CommandState::Rejected)
        {
            const uint16_t code=static_cast<uint16_t>(status.code);
            if ((calibration_page==2 && code!=0x101 && code!=0x102) ||
                (calibration_page==3 && code!=0x103) ||
                (calibration_page==0 && (code<0x201 || code>0x205)) ||
                (calibration_page==1 && (code<0x301 || code>0x305)))
                return "";
        }
        switch (status.state)
        {
        case CommandState::Preparing: return "SITZUNG WIRD GEPRÜFT";
        case CommandState::Pending: return "HALMET: ERGEBNIS AUSSTEHEND";
        case CommandState::ReadingBack: return "HALMET: RÜCKLESEN AUSSTEHEND";
        case CommandState::Success: return "HALMET: BESTÄTIGT";
        case CommandState::UnknownOutcome: return "ERGEBNIS UNBEKANNT - KEINE ÄNDERUNG";
        case CommandState::BootChanged: return "HALMET NEUSTART - NEU PRÜFEN";
        case CommandState::Unavailable: return "HALMET / SITZUNG NICHT VERFÜGBAR";
        case CommandState::Rejected:
            if(status.exception==6)return "HALMET: BUSY - NICHT ANGENOMMEN";
            if(status.exception)return "MODBUS: BEFEHL ABGELEHNT";
            switch (status.result)
            {
            case 3: return "HALMET: UNGÜLTIGER PARAMETER";
            case 8: return "HALMET: QUELLE NICHT VERFÜGBAR";
            case 9: return "HALMET: QUELLE VERALTET";
            case 10: return "HALMET: MESSUNG UNGÜLTIG";
            case 11: return "HALMET: KALIBRIERUNG UNPLAUSIBEL";
            case 12: return "HALMET: SPEICHERFEHLER";
            case 13: return "HALMET: KONFLIKT - NEU PRÜFEN";
            default: return "HALMET: ABGELEHNT";
            }
        default: return "";
        }
    }
    static lv_font_t font18, font22, font24, font32, font48;

    int knots_to_beaufort(float knots)
    {
        if (knots < 1.0f) return 0;
        if (knots < 4.0f) return 1;
        if (knots < 7.0f) return 2;
        if (knots < 11.0f) return 3;
        if (knots < 16.0f) return 4;
        if (knots < 22.0f) return 5;
        if (knots < 28.0f) return 6;
        if (knots < 34.0f) return 7;
        if (knots < 41.0f) return 8;
        if (knots < 48.0f) return 9;
        if (knots < 56.0f) return 10;
        if (knots < 64.0f) return 11;
        return 12;
    }

    const char *degrees_to_compass_16(float degrees)
    {
        static const char *directions[16] = {
            "N", "NNO", "NO", "ONO", "O", "OSO", "SO", "SSO",
            "S", "SSW", "SW", "WSW", "W", "WNW", "NW", "NNW"};
        float normalized = fmodf(degrees, 360.0f);
        if (normalized < 0.0f)
            normalized += 360.0f;
        const int index = static_cast<int>(floorf((normalized + 11.25f) / 22.5f)) % 16;
        return directions[index];
    }

    static void init_fonts()
    {
        font18=lv_font_montserrat_18; font18.fallback=&sv_latin_18;
        font22=lv_font_montserrat_22; font22.fallback=&sv_latin_22;
        font24=lv_font_montserrat_24; font24.fallback=&sv_latin_24;
        font32=lv_font_montserrat_32; font32.fallback=&sv_latin_32;
        font48=lv_font_montserrat_48; font48.fallback=&sv_latin_48;
    }

    static const lv_font_t *with_latin(const lv_font_t *font)
    {
        if(font==&lv_font_montserrat_18) return &font18;
        if(font==&lv_font_montserrat_22) return &font22;
        if(font==&lv_font_montserrat_24) return &font24;
        if(font==&lv_font_montserrat_32) return &font32;
        if(font==&lv_font_montserrat_48) return &font48;
        return font;
    }

    static void square(lv_obj_t *obj)
    {
        lv_obj_set_style_radius(obj, 0, LV_PART_MAIN);
        lv_obj_set_style_shadow_width(obj, 0, LV_PART_MAIN);
    }

    static void style_panel(lv_obj_t *obj, uint32_t color = COLOR_PANEL)
    {
        square(obj);
        lv_obj_set_style_bg_color(obj, themed(color), LV_PART_MAIN);
        lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, LV_PART_MAIN);
        lv_obj_set_style_border_color(obj, themed(COLOR_BORDER), LV_PART_MAIN);
        lv_obj_set_style_border_width(obj, 1, LV_PART_MAIN);
        lv_obj_set_style_pad_all(obj, 0, LV_PART_MAIN);
        lv_obj_clear_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
    }

    static lv_obj_t *mklabel(lv_obj_t *parent, const char *text, const lv_font_t *font,
                             uint32_t color = COLOR_TEXT)
    {
        lv_obj_t *obj = lv_label_create(parent);
        lv_label_set_text(obj, text);
        lv_obj_set_style_text_font(obj, with_latin(font), LV_PART_MAIN);
        lv_obj_set_style_text_color(obj, themed(color), LV_PART_MAIN);
        return obj;
    }

    static lv_obj_t *mkbutton(lv_obj_t *parent, const char *text,
                              int x, int y, int w, int h,
                              lv_event_cb_t callback, intptr_t user_data = 0)
    {
        lv_obj_t *btn = lv_button_create(parent);
        lv_obj_set_pos(btn, x, y);
        lv_obj_set_size(btn, w, h);
        square(btn);
        lv_obj_set_style_bg_color(btn, themed(COLOR_PANEL), LV_PART_MAIN);
        lv_obj_set_style_border_color(btn, themed(COLOR_BORDER), LV_PART_MAIN);
        lv_obj_set_style_border_width(btn, 1, LV_PART_MAIN);
        lv_obj_set_style_pad_all(btn, 0, LV_PART_MAIN);
        lv_obj_t *txt = mklabel(btn, text, &lv_font_montserrat_18);
        lv_obj_center(txt);
        if (callback != nullptr)
        {
            lv_obj_add_event_cb(btn, callback, LV_EVENT_CLICKED,
                                reinterpret_cast<void *>(user_data));
        }
        return btn;
    }

    static void update_status_indicators()
    {
        const lv_color_t gps_color = m.gps ? themed(COLOR_ONLINE) : themed_offline();
        const lv_color_t n2k_color = m.n2k ? themed(COLOR_ONLINE) : themed_offline();
        const lv_color_t halmet_color = m.halmet ? themed(COLOR_ONLINE) : themed_offline();

        lv_obj_set_style_text_color(gpsStatusIcon, gps_color, LV_PART_MAIN);
        lv_obj_set_style_text_color(n2kStatusL, n2k_color, LV_PART_MAIN);
        lv_obj_set_style_border_color(halmetStatusRing, halmet_color, LV_PART_MAIN);
        for (int i = 0; i < 4; ++i)
            lv_obj_set_style_line_color(halmetStatusLines[i], halmet_color, LV_PART_MAIN);
    }

    static void update_time_display()
    {
        char date_text[9] = "--.--.--";
        char utc_clock[6] = "--:--";
        char utc_text[10] = "UTC --:--";
        bool utc_valid = false;

        if (m.utc_time_valid)
        {
            const time_t utc_seconds = static_cast<time_t>(m.utc_timestamp_ms / 1000);
            struct tm utc_parts = {};
            if (gmtime_r(&utc_seconds, &utc_parts) != nullptr &&
                strftime(date_text, sizeof(date_text), "%d.%m.%y", &utc_parts) == 8 &&
                strftime(utc_clock, sizeof(utc_clock), "%H:%M", &utc_parts) == 5)
            {
                snprintf(utc_text, sizeof(utc_text), "UTC %s", utc_clock);
                utc_valid = true;
            }
            else
            {
                snprintf(date_text, sizeof(date_text), "--.--.--");
                snprintf(utc_clock, sizeof(utc_clock), "--:--");
                snprintf(utc_text, sizeof(utc_text), "UTC --:--");
            }
        }

        const bool local_valid = m.utc_time_valid && m.local_utc_offset_valid && m.local_time_valid;
        lv_label_set_text(dateL, date_text);
        lv_label_set_text(utcTimeL, utc_text);
        lv_label_set_text(localTimeL, local_valid ? m.local_time : "--:--");
        const lv_color_t valid_color = themed(COLOR_TEXT);
        const lv_color_t invalid_color = themed(COLOR_MUTED);
        lv_obj_set_style_text_color(dateL, utc_valid ? valid_color : invalid_color, LV_PART_MAIN);
        lv_obj_set_style_text_color(utcTimeL, utc_valid ? valid_color : invalid_color, LV_PART_MAIN);
        lv_obj_set_style_text_color(localTimePrefixL, local_valid ? valid_color : invalid_color, LV_PART_MAIN);
        lv_obj_set_style_text_color(localTimeL, local_valid ? valid_color : invalid_color, LV_PART_MAIN);
    }

    static void set_menu_visible(bool visible)
    {
        menu_open = visible;
        const int right = current_page == PAGE_HOME
                              ? (right_open ? RIGHT_X : W)
                              : W;
        if (visible)
        {
            lv_obj_clear_flag(menu, LV_OBJ_FLAG_HIDDEN);
            lv_obj_set_x(mainc, CONTENT_X);
            lv_obj_set_width(mainc, right - CONTENT_X);
        }
        else
        {
            lv_obj_add_flag(menu, LV_OBJ_FLAG_HIDDEN);
            lv_obj_set_x(mainc, 0);
            lv_obj_set_width(mainc, right);
        }
    }

    static void toggle_menu(lv_event_t *)
    {
        set_menu_visible(!menu_open);
    }

    static void drawer_anim_x(void *obj, int32_t x)
    {
        lv_obj_set_x(static_cast<lv_obj_t *>(obj), x);
        if (current_page == PAGE_HOME)
        {
            const int left = menu_open ? CONTENT_X : 0;
            lv_obj_set_width(mainc, x - left);
        }
    }

    static void update_drawer_control()
    {
        if (drawerToggleLabel != nullptr)
            lv_label_set_text(drawerToggleLabel, right_open ? LV_SYMBOL_RIGHT : LV_SYMBOL_LEFT);
    }

    static void toggle_drawer(lv_event_t *)
    {
        right_open = !right_open;
        update_drawer_control();

        lv_anim_del(rightc, drawer_anim_x);
        lv_anim_t animation;
        lv_anim_init(&animation);
        lv_anim_set_var(&animation, rightc);
        lv_anim_set_values(&animation, lv_obj_get_x(rightc),
                           right_open ? RIGHT_X : W);
        lv_anim_set_time(&animation, 220);
        lv_anim_set_path_cb(&animation, lv_anim_path_ease_out);
        lv_anim_set_exec_cb(&animation, drawer_anim_x);
        lv_anim_start(&animation);
    }

    static void clear_page(bool show_right)
    {
        calibration_leave();
        for (int i = 0; i < 3; ++i)
            themeButtons[i] = nullptr;
        latL = nullptr;
        lonL = nullptr;
        homeGpsHintL = nullptr;
        motorRpmHoursL = nullptr;
        motorHoursL = nullptr;
        motorScale = nullptr;
        motorNeedle = nullptr;
        reset_tank(motorTank);
        reset_tank(waterTank);
        reset_tank(tanksDiesel);
        wxv = WxView{};
        lv_anim_del(&environment, environment_roll_animation);
        environment = EnvironmentView{};
        graphBody = nullptr;
        graphChart = nullptr;
        graphSeries = nullptr;
        graphSeries2 = nullptr;
        graphGustL = nullptr;
        graphNameL = nullptr;
        graphValueL = nullptr;
        graphYTitleL = nullptr;
        graphXTitleL = nullptr;
        graphXBtn = nullptr;
        graphRangePopup = nullptr;
        for (int i = 0; i < 4; ++i)
            graphRangeBtns[i] = nullptr;
        for (int i = 0; i < 8; ++i)
            graphYLab[i] = nullptr;
        for (int i = 0; i < 5; ++i)
            graphXLab[i] = nullptr;
        graphNy = 0;
        graphNx = 0;
        for (int i = 0; i < 5; ++i)
            graphTabs[i] = nullptr;
        alarmBody = nullptr;
        settingsBody = nullptr;
        diagnosticsL = nullptr;
        firmwareDiagnosticsL = nullptr;
        lv_obj_clean(mainc);
        const int left = menu_open ? CONTENT_X : 0;
        const int right = show_right
                              ? (right_open ? RIGHT_X : W)
                              : W;
        lv_obj_set_pos(mainc, left, CONTENT_Y);
        lv_obj_set_size(mainc, right - left, CONTENT_H);
        if (show_right)
        {
            lv_anim_del(rightc, drawer_anim_x);
            lv_obj_set_x(rightc, right);
            lv_obj_clear_flag(rightc, LV_OBJ_FLAG_HIDDEN);
            lv_obj_clear_flag(drawerToggle, LV_OBJ_FLAG_HIDDEN);
            update_drawer_control();
        }
        else
        {
            lv_obj_add_flag(rightc, LV_OBJ_FLAG_HIDDEN);
            lv_obj_add_flag(drawerToggle, LV_OBJ_FLAG_HIDDEN);
        }
    }

    static void page_title(const char *text)
    {
        lv_obj_t *title = mklabel(mainc, text, &lv_font_montserrat_24);
        lv_obj_set_pos(title, 24, 18);
    }

    static lv_obj_t *info_panel(int x, int y, int w, int h,
                                const char *title, const char *value,
                                lv_obj_t **value_label = nullptr)
    {
        lv_obj_t *panel = lv_obj_create(mainc);
        lv_obj_set_pos(panel, x, y);
        lv_obj_set_size(panel, w, h);
        style_panel(panel);
        lv_obj_t *heading = mklabel(panel, title, &lv_font_montserrat_18, COLOR_MUTED);
        lv_obj_set_pos(heading, 14, 12);
        lv_obj_t *val = mklabel(panel, value, &lv_font_montserrat_32);
        lv_obj_set_style_text_align(val, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
        lv_obj_align(val, LV_ALIGN_CENTER, 0, 12);
        if (value_label != nullptr)
            *value_label = val;
        return panel;
    }

    // Deterministic temporary test level: 35 % -> 10 % -> 35 % every 60 s.
    static float tank_test_level(uint32_t offset_ms)
    {
        const float t = static_cast<float>((millis() + offset_ms) % 60000U) / 1000.0f;
        const float tri = t < 30.0f ? t / 30.0f : (60.0f - t) / 30.0f;
        return 35.0f - 25.0f * tri;
    }

    static void build_tank(TankView &t, const char *name, int cx, int top, int cols, int w, int h)
    {
        t.cols = cols;
        t.w = w;
        t.h = h;
        lv_obj_t *label = mklabel(mainc, name, &lv_font_montserrat_24, COLOR_MUTED);
        lv_obj_set_width(label, 200);
        lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
        lv_obj_set_pos(label, cx - 100, top);
        lv_obj_t *tank = lv_obj_create(mainc);
        lv_obj_set_pos(tank, cx - (w + 2 * TANK_BORDER) / 2, top + 36);
        lv_obj_set_size(tank, w + 2 * TANK_BORDER, h + 2 * TANK_BORDER);
        style_panel(tank);
        lv_obj_set_style_border_color(tank, themed(COLOR_MUTED), LV_PART_MAIN);
        lv_obj_set_style_border_width(tank, TANK_BORDER, LV_PART_MAIN);
        for (int i = 0; i < cols; ++i)
        {
            lv_obj_t *c = lv_obj_create(tank);
            square(c);
            lv_obj_set_style_bg_opa(c, LV_OPA_COVER, LV_PART_MAIN);
            lv_obj_set_style_border_width(c, 0, LV_PART_MAIN);
            lv_obj_set_style_pad_all(c, 0, LV_PART_MAIN);
            lv_obj_clear_flag(c, LV_OBJ_FLAG_SCROLLABLE);
            lv_obj_clear_flag(c, LV_OBJ_FLAG_CLICKABLE);
            t.col[i] = c;
        }
        t.pct = mklabel(tank, "-- %", &lv_font_montserrat_32);
        lv_obj_set_width(t.pct, w);
        lv_obj_set_style_text_align(t.pct, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
        t.liters = mklabel(mainc, simulation_enabled() ? "-- l / 150 l" : "-- l / -- l",
                           &lv_font_montserrat_24);
        lv_obj_set_width(t.liters, 200);
        lv_obj_set_style_text_align(t.liters, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
        lv_obj_set_pos(t.liters, cx - 100, top + 36 + h + 2 * TANK_BORDER + 12);
    }

    static void update_tank(TankView &t, float pct, bool water, lv_color_t value_color)
    {
        if (t.pct == nullptr)
            return;
        if (!simulation_enabled())
        {
            const float liters = water ? m.fresh : m.diesel;
            const float capacity = water ? m.fresh_capacity : m.diesel_capacity;
            const uint16_t flags = water ? m.fresh_configuration_flags : m.diesel_configuration_flags;
            char text[48], amount[16], total[16];
            if (isfinite(liters) && liters >= 0.0f) snprintf(amount,sizeof(amount),"%.0f",liters);
            else snprintf(amount,sizeof(amount),"--");
            if (isfinite(capacity) && capacity >= 0.0f) snprintf(total,sizeof(total),"%.0f",capacity);
            else snprintf(total,sizeof(total),"--");
            snprintf(text,sizeof(text),"%s l / %s l%s",amount,total,
                     isfinite(capacity) && (flags&2) ? " *" : "");
            lv_label_set_text(t.liters, text);
            if (!isfinite(pct) || pct < 0.0f || pct > 100.0f)
            {
                for (int i = 0; i < t.cols; ++i)
                    lv_obj_add_flag(t.col[i], LV_OBJ_FLAG_HIDDEN);
                lv_label_set_text(t.pct, "-- %");
                return;
            }
        }
        if (!(pct > 0.0f))
            pct = 0.0f;
        if (pct > 100.0f)
            pct = 100.0f;
        const int level_h = static_cast<int>(t.h * pct / 100.0f + 0.5f);
        // >= 30 % normal, 15..30 % orange, < 15 % red; applies to the liquid only.
        uint32_t fill_hex;
        lv_opa_t fill_opa = LV_OPA_60;
        if (pct < 15.0f)
        {
            fill_hex = 0xC62828;
            fill_opa = LV_OPA_COVER;
        }
        else if (pct < 30.0f)
        {
            fill_hex = night_theme ? 0x8C5A0C : 0xF2A03D;
            fill_opa = night_theme ? LV_OPA_70 : LV_OPA_COVER;
        }
        else if (night_theme)
        {
            fill_hex = water ? 0x7A1E18 : 0x9C4A22;
        }
        else
        {
            fill_hex = water ? 0x3A7CA5 : 0xA8691A;
        }
        const lv_color_t fill = lv_color_hex(fill_hex);
        const int col_w = t.w / t.cols;
        const int base = level_h < TANK_WAVE_AMP ? TANK_WAVE_AMP
                         : (level_h > t.h - TANK_WAVE_AMP ? t.h - TANK_WAVE_AMP : level_h);
        for (int i = 0; i < t.cols; ++i)
        {
            if (level_h <= 0)
            {
                lv_obj_add_flag(t.col[i], LV_OBJ_FLAG_HIDDEN);
                continue;
            }
            int h = base + static_cast<int>(lroundf(TANK_WAVE_AMP * sinf(i * 12.5663706f / t.cols)));
            if (h > t.h)
                h = t.h;
            if (h < 1)
                h = 1;
            lv_obj_clear_flag(t.col[i], LV_OBJ_FLAG_HIDDEN);
            lv_obj_set_size(t.col[i], col_w, h);
            lv_obj_set_pos(t.col[i], i * col_w, t.h - h);
            lv_obj_set_style_bg_color(t.col[i], fill, LV_PART_MAIN);
            lv_obj_set_style_bg_opa(t.col[i], fill_opa, LV_PART_MAIN);
        }
        char text[24];
        snprintf(text, sizeof(text), "%.0f %%", pct);
        lv_label_set_text(t.pct, text);
        lv_obj_set_style_text_color(t.pct, pct >= 30.0f ? value_color : themed(COLOR_TEXT), LV_PART_MAIN);
        int cy = t.h - level_h / 2;
        if (cy < 24)
            cy = 24;
        if (cy > t.h - 24)
            cy = t.h - 24;
        lv_obj_align(t.pct, LV_ALIGN_TOP_MID, 0, cy - 20);
        if (simulation_enabled())
        {
            snprintf(text, sizeof(text), "%.0f l / %d l", floorf(pct * TANK_CAPACITY_L / 100.0f + 0.5f),
                     TANK_CAPACITY_L);
            lv_label_set_text(t.liters, text);
        }
        lv_obj_set_style_text_color(t.liters, value_color, LV_PART_MAIN);
    }

    static void update_home_gps()
    {
        if (!m.position_valid)
        {
            homeGpsUpdated = false;
            homeGpsLat[0] = '\0';
            homeGpsLon[0] = '\0';
        }
        if (latL == nullptr || lonL == nullptr || homeGpsHintL == nullptr)
            return;
        const uint32_t now = millis();
        if (!m.position_valid)
        {
            lv_label_set_text(latL, "--");
            lv_label_set_text(lonL, "--");
        }
        else if (!homeGpsUpdated || now - homeGpsUpdatedMs >= 30000U)
        {
            snprintf(homeGpsLat, sizeof(homeGpsLat), "%s", m.lat);
            snprintf(homeGpsLon, sizeof(homeGpsLon), "%s", m.lon);
            lv_label_set_text(latL, homeGpsLat);
            lv_label_set_text(lonL, homeGpsLon);
            homeGpsUpdatedMs = now;
            homeGpsUpdated = true;
        }
        const uint32_t elapsed = now - homeGpsUpdatedMs;
        const int seconds = homeGpsUpdated && elapsed < 30000U ? static_cast<int>(elapsed / 1000U) : -1;
        if (seconds != homeGpsSeconds)
        {
            char text[80];
            if (seconds >= 0)
                snprintf(text, sizeof(text), "GPS-Anzeige wurde vor %d Sekunden aktualisiert", seconds);
            else
                snprintf(text, sizeof(text), "GPS-Anzeige wurde vor -- Sekunden aktualisiert");
            lv_label_set_text(homeGpsHintL, text);
            homeGpsSeconds = seconds;
        }
    }

    static void update_page_values()
    {
        const lv_color_t value_color = themed(simulation_enabled() ? COLOR_TEST_DATA : COLOR_TEXT);
        const lv_color_t muted_color = themed(COLOR_MUTED);
        update_home_gps();
        if (latL != nullptr && lonL != nullptr && m.position_valid)
        {
            lv_obj_set_style_text_color(latL, value_color, LV_PART_MAIN);
            lv_obj_set_style_text_color(lonL, value_color, LV_PART_MAIN);
        }

        char value_text[48];
        if (current_page == PAGE_HOME)
        {
            const bool depth_valid = m.depth_validity == ValueValidity::Valid;
            const bool depth_shallow = depth_valid && m.depth < 2.5f;
            if (depthTile != nullptr)
                lv_obj_set_style_bg_color(depthTile,
                                          depth_shallow ? lv_color_hex(0xC62828) : themed(COLOR_PANEL),
                                          LV_PART_MAIN);
            if (depthNameL != nullptr)
                lv_obj_set_style_text_color(depthNameL,
                                            depth_shallow ? lv_color_hex(COLOR_MUTED) : muted_color,
                                            LV_PART_MAIN);
            if (rightValueL[0] != nullptr)
            {
                snprintf(value_text, sizeof(value_text),
                         !simulation_enabled() && !isfinite(m.sog) ? "-- kn" : "%.1f kn", m.sog);
                lv_label_set_text(rightValueL[0], value_text);
                lv_obj_set_style_text_color(rightValueL[0], value_color, LV_PART_MAIN);
            }
            if (rightValueL[1] != nullptr)
            {
                if (depth_valid)
                    snprintf(value_text, sizeof(value_text), "%.1f m", m.depth);
                else
                    snprintf(value_text, sizeof(value_text), "--.- m");
                lv_label_set_text(rightValueL[1], value_text);
                lv_obj_set_style_text_color(rightValueL[1],
                                            depth_shallow ? lv_color_hex(COLOR_TEXT) :
                                            (depth_valid ? value_color : muted_color),
                                            LV_PART_MAIN);
            }
            if (rightValueL[2] != nullptr)
            {
                if (m.tws_validity == ValueValidity::Valid)
                    snprintf(value_text, sizeof(value_text), "%.1f kn", m.tws);
                else
                    snprintf(value_text, sizeof(value_text), "--.- kn");
                lv_label_set_text(rightValueL[2], value_text);
                lv_obj_set_style_text_color(rightValueL[2],
                                            m.tws_validity == ValueValidity::Valid ? value_color : muted_color,
                                            LV_PART_MAIN);
            }
            if (rightValueSubL[2] != nullptr)
            {
                if (m.tws_validity == ValueValidity::Valid)
                    snprintf(value_text, sizeof(value_text), "%d Bft", knots_to_beaufort(m.tws));
                else
                    snprintf(value_text, sizeof(value_text), "-- Bft");
                lv_label_set_text(rightValueSubL[2], value_text);
                lv_obj_set_style_text_color(rightValueSubL[2],
                                            m.tws_validity == ValueValidity::Valid ? value_color : muted_color,
                                            LV_PART_MAIN);
            }
            if (rightValueL[3] != nullptr)
            {
                if (m.twd_validity == ValueValidity::Valid)
                    snprintf(value_text, sizeof(value_text), "%.0f°", m.twd);
                else
                    snprintf(value_text, sizeof(value_text), "---°");
                lv_label_set_text(rightValueL[3], value_text);
                lv_obj_set_style_text_color(rightValueL[3],
                                            m.twd_validity == ValueValidity::Valid ? value_color : muted_color,
                                            LV_PART_MAIN);
            }
            if (rightValueSubL[3] != nullptr)
            {
                if (m.twd_validity == ValueValidity::Valid)
                    lv_label_set_text(rightValueSubL[3], degrees_to_compass_16(m.twd));
                else
                    lv_label_set_text(rightValueSubL[3], "---");
                lv_obj_set_style_text_color(rightValueSubL[3],
                                            m.twd_validity == ValueValidity::Valid ? value_color : muted_color,
                                            LV_PART_MAIN);
            }
        }
        if (motorRpmHoursL != nullptr)
        {
            snprintf(value_text, sizeof(value_text),
                     !simulation_enabled() && !isfinite(m.rpm) ? "--" : "%.0f", m.rpm);
            lv_label_set_text(motorRpmHoursL, value_text);
            lv_obj_set_style_text_color(motorRpmHoursL, value_color, LV_PART_MAIN);
        }
        if (motorHoursL != nullptr)
        {
            snprintf(value_text, sizeof(value_text),
                     !simulation_enabled() && !isfinite(m.hours) ? "-- h" : "%.1f h", motor_hours_value());
            lv_label_set_text(motorHoursL, value_text);
            lv_obj_set_style_text_color(motorHoursL, value_color, LV_PART_MAIN);
        }
        if (motorScale != nullptr && motorNeedle != nullptr)
        {
            if (!simulation_enabled() && !isfinite(m.rpm))
                lv_obj_add_flag(motorNeedle, LV_OBJ_FLAG_HIDDEN);
            else
                lv_obj_clear_flag(motorNeedle, LV_OBJ_FLAG_HIDDEN);
            float rpm = m.rpm;
            if (!(rpm > 0.0f))
                rpm = 0.0f;
            if (rpm > RPM_MAX)
                rpm = RPM_MAX;
            lv_scale_set_line_needle_value(motorScale, motorNeedle, 170, static_cast<int32_t>(rpm));
            lv_obj_set_style_line_color(motorNeedle, value_color, LV_PART_MAIN);
        }
        update_tank(motorTank, simulation_enabled() ? tank_test_level(17000) : m.diesel_percent, false, value_color);
        update_tank(waterTank, simulation_enabled() ? tank_test_level(0) : m.fresh_percent, true, value_color);
        update_tank(tanksDiesel, simulation_enabled() ? tank_test_level(17000) : m.diesel_percent, false,
                    value_color);
    }

    static void show_home()
    {
        clear_page(true);
        lv_obj_t *name = mklabel(mainc, "SV Malé     call sign DJ5057",
                                 &lv_font_montserrat_48);
        lv_obj_align(name, LV_ALIGN_TOP_MID, 0, 24);
        latL = mklabel(mainc, "--°--.---' -", &lv_font_montserrat_48);
        lv_obj_align(latL, LV_ALIGN_TOP_MID, 0, 220);
        lonL = mklabel(mainc, "---°--.---' -", &lv_font_montserrat_48);
        lv_obj_align(lonL, LV_ALIGN_TOP_MID, 0, 300);
        if (homeGpsUpdated && m.position_valid)
        {
            lv_label_set_text(latL, homeGpsLat);
            lv_label_set_text(lonL, homeGpsLon);
        }
        homeGpsSeconds = -1;
        homeGpsHintL = mklabel(mainc,
                                "GPS-Anzeige wurde vor -- Sekunden aktualisiert",
                                &lv_font_montserrat_18, COLOR_MUTED);
        lv_obj_set_pos(homeGpsHintL, 24, 490);
        update_page_values();
    }

    // Scale parts are not covered by remap_tree, so they are colored explicitly (also on theme change).
    static void style_rpm_gauge()
    {
        if (motorScale == nullptr)
            return;
        const lv_color_t text = themed(COLOR_TEXT);
        const lv_color_t muted = themed(COLOR_MUTED);
        lv_obj_set_style_line_color(motorScale, muted, LV_PART_MAIN);
        lv_obj_set_style_line_color(motorScale, text, LV_PART_INDICATOR);
        lv_obj_set_style_line_color(motorScale, muted, LV_PART_ITEMS);
    }

    static void show_motor()
    {
        clear_page(false);
        page_title("MOTOR");

        lv_obj_t *panel = lv_obj_create(mainc);
        lv_obj_set_pos(panel, 23, 7);
        lv_obj_set_size(panel, 540, 530);
        lv_obj_set_style_bg_opa(panel, LV_OPA_TRANSP, LV_PART_MAIN);
        lv_obj_set_style_border_width(panel, 0, LV_PART_MAIN);
        lv_obj_set_style_shadow_width(panel, 0, LV_PART_MAIN);
        lv_obj_set_style_pad_all(panel, 0, LV_PART_MAIN);
        lv_obj_clear_flag(panel, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_clear_flag(panel, LV_OBJ_FLAG_CLICKABLE);

        constexpr int scale_size = 400;
        constexpr int label_radius = scale_size / 2 + 34;
        motorScale = lv_scale_create(panel);
        lv_obj_set_size(motorScale, scale_size, scale_size);
        lv_obj_align(motorScale, LV_ALIGN_CENTER, 0, 0);
        lv_scale_set_mode(motorScale, LV_SCALE_MODE_ROUND_INNER);
        lv_scale_set_range(motorScale, 0, static_cast<int32_t>(RPM_MAX));
        lv_scale_set_angle_range(motorScale, 270);
        lv_scale_set_rotation(motorScale, 135);
        lv_scale_set_total_tick_count(motorScale, 41);
        lv_scale_set_major_tick_every(motorScale, 5);
        lv_scale_set_label_show(motorScale, false);
        lv_obj_set_style_bg_opa(motorScale, LV_OPA_TRANSP, LV_PART_MAIN);
        lv_obj_set_style_border_width(motorScale, 0, LV_PART_MAIN);
        lv_obj_set_style_pad_all(motorScale, 0, LV_PART_MAIN);
        lv_obj_set_style_line_width(motorScale, 2, LV_PART_MAIN);
        lv_obj_set_style_line_width(motorScale, 4, LV_PART_INDICATOR);
        lv_obj_set_style_length(motorScale, 24, LV_PART_INDICATOR);
        lv_obj_set_style_line_width(motorScale, 2, LV_PART_ITEMS);
        lv_obj_set_style_length(motorScale, 12, LV_PART_ITEMS);
        lv_obj_remove_flag(motorScale, LV_OBJ_FLAG_CLICKABLE);
        style_rpm_gauge();

        // Labels are placed outside the tick ring so they can never cover ticks.
        for (int v = 0; v <= 4000; v += 500)
        {
            char txt[6];
            snprintf(txt, sizeof(txt), "%d", v);
            lv_obj_t *lbl = mklabel(panel, txt, &lv_font_montserrat_22);
            const float a = (135.0f + 270.0f * v / RPM_MAX) * 3.14159265f / 180.0f;
            lv_obj_align(lbl, LV_ALIGN_CENTER,
                         static_cast<int>(label_radius * cosf(a) + (cosf(a) >= 0 ? 0.5f : -0.5f)),
                         static_cast<int>(label_radius * sinf(a) + (sinf(a) >= 0 ? 0.5f : -0.5f)));
        }

        motorNeedle = lv_line_create(motorScale);
        lv_obj_set_style_line_width(motorNeedle, 6, LV_PART_MAIN);
        lv_obj_set_style_line_rounded(motorNeedle, true, LV_PART_MAIN);
        lv_obj_set_style_line_color(motorNeedle, themed(COLOR_TEXT), LV_PART_MAIN);

        lv_obj_t *hub = lv_obj_create(panel);
        lv_obj_set_size(hub, 24, 24);
        lv_obj_align(hub, LV_ALIGN_CENTER, 0, 0);
        lv_obj_set_style_radius(hub, LV_RADIUS_CIRCLE, LV_PART_MAIN);
        lv_obj_set_style_bg_color(hub, themed(COLOR_TEXT), LV_PART_MAIN);
        lv_obj_set_style_bg_opa(hub, LV_OPA_COVER, LV_PART_MAIN);
        lv_obj_set_style_border_width(hub, 0, LV_PART_MAIN);
        lv_obj_set_style_shadow_width(hub, 0, LV_PART_MAIN);
        lv_obj_clear_flag(hub, LV_OBJ_FLAG_CLICKABLE);

        motorRpmHoursL = mklabel(panel, "----", &lv_font_montserrat_48);
        lv_obj_align(motorRpmHoursL, LV_ALIGN_CENTER, 0, 62);
        lv_obj_t *unit = mklabel(panel, "U/min", &lv_font_montserrat_22, COLOR_MUTED);
        lv_obj_align(unit, LV_ALIGN_CENTER, 0, 106);
        motorHoursL = mklabel(panel, "---.- h", &lv_font_montserrat_22);
        lv_obj_align(motorHoursL, LV_ALIGN_CENTER, 0, 136);

        build_tank(motorTank, "DIESEL", 733, 76, 24, 144, 274);
        update_page_values();
    }

    static void show_tanks()
    {
        clear_page(false);
        page_title("TANKSTÄNDE");
        build_tank(waterTank, "WASSER", 230, 70, 32, 256, 330);
        build_tank(tanksDiesel, "DIESEL", 650, 70, 32, 256, 330);
        update_page_values();
    }

    static bool wx_at(MeteoField field, uint16_t minutes_ago, float scale, float &out)
    {
        int16_t v;
        if (!meteo_history_at(field, minutes_ago, minutes_ago >= 720 ? 10 : 3, v))
            return false;
        out = v * scale;
        return true;
    }

    // Net direction change over the window from shortest-path steps (unwrapped), no filtering.
    static bool wx_dir_delta(uint16_t window, int &delta)
    {
        static int16_t buf[180];
        if (window > 180 || !meteo_history_snapshot(MeteoField::Twd, window, buf))
            return false;
        int first = -1, last = -1, prev = 0, acc = 0;
        for (int i = 0; i < window; ++i)
        {
            if (buf[i] == METEO_SNAPSHOT_INVALID)
                continue;
            if (first < 0)
                first = i;
            else
            {
                int d = buf[i] - prev;
                while (d > 180)
                    d -= 360;
                while (d < -180)
                    d += 360;
                acc += d;
            }
            prev = buf[i];
            last = i;
        }
        if (first < 0 || first > window / 6 || last < window - 3)
            return false;
        delta = acc;
        return true;
    }

    static void wx_add(char (*s)[48], int &n, const char *fmt, ...)
    {
        if (n >= 3)
            return;
        va_list a;
        va_start(a, fmt);
        vsnprintf(s[n], 48, fmt, a);
        va_end(a);
        ++n;
    }

    static void weather_layout()
    {
        if (wxv.main == nullptr)
            return;
        const int pw = lv_obj_get_width(mainc) - 48;
        lv_obj_set_width(wxv.main, pw);
        lv_obj_set_width(wxv.primL, pw - 40);
        for (int i = 0; i < 3; ++i)
            lv_obj_set_width(wxv.obsL[i], pw - 40);
    }

    static void weather_refresh()
    {
        if (wxv.main == nullptr)
            return;
        const lv_color_t val_color = themed(simulation_enabled() ? COLOR_TEST_DATA : COLOR_TEXT);
        char t[64];

        float p6 = 0, dP3 = 0, dP12 = 0, dT3 = 0, dH3 = 0, dW1 = 0, dG1 = 0, x = 0;
        int dDir1 = 0, dDir3 = 0;
        const bool okP = m.meteo_valid & METEO_VALID_PRESSURE;
        const bool hasP3 = okP && wx_at(MeteoField::Pressure, 180, 0.1f, x) && ((dP3 = m.pressure - x), true);
        const bool hasP12 = okP && wx_at(MeteoField::Pressure, 720, 0.1f, x) && ((dP12 = m.pressure - x), true);
        const bool hasP6 = okP && wx_at(MeteoField::Pressure, 360, 0.1f, p6);
        const bool hasT3 = (m.meteo_valid & METEO_VALID_TEMPERATURE) && wx_at(MeteoField::Temperature, 180, 0.1f, x) &&
                           ((dT3 = m.outside - x), true);
        const bool hasH3 = (m.meteo_valid & METEO_VALID_HUMIDITY) && wx_at(MeteoField::Humidity, 180, 1.0f, x) &&
                           ((dH3 = m.humidity - x), true);
        const bool hasW1 = (m.meteo_valid & METEO_VALID_TWS) && wx_at(MeteoField::Tws, 60, 0.1f, x) &&
                           ((dW1 = m.tws - x), true);
        const bool okG = m.meteo_valid & METEO_VALID_GUST;
        const bool hasG1 = okG && wx_at(MeteoField::Gust, 60, 0.1f, x) && ((dG1 = m.gust - x), true);
        const bool hasD1 = (m.meteo_valid & METEO_VALID_TWD) && wx_dir_delta(60, dDir1);
        const bool hasD3 = (m.meteo_valid & METEO_VALID_TWD) && wx_dir_delta(180, dDir3);

        // Lowest pressure of the last 6 h and its age (rule: frontal passage).
        float pmin = 0;
        int pminAge = 0;
        bool hasMin = false;
        if (hasP6)
        {
            static int16_t pb[360];
            if (meteo_history_snapshot(MeteoField::Pressure, 360, pb))
            {
                for (int i = 0; i < 360; ++i)
                {
                    if (pb[i] == METEO_SNAPSHOT_INVALID)
                        continue;
                    if (!hasMin || pb[i] * 0.1f < pmin)
                    {
                        pmin = pb[i] * 0.1f;
                        pminAge = 359 - i;
                        hasMin = true;
                    }
                }
            }
        }

        // Header values
        if (okP)
            snprintf(t, sizeof(t), "%.1f hPa", m.pressure);
        else
            snprintf(t, sizeof(t), "--- hPa");
        lv_label_set_text(wxv.pL, t);
        if (hasP3)
            snprintf(t, sizeof(t), "%+.1f hPa / 3 h", dP3);
        else
            snprintf(t, sizeof(t), "--- hPa / 3 h");
        lv_label_set_text(wxv.dL, t);
        snprintf(t, sizeof(t), (m.meteo_valid & METEO_VALID_TEMPERATURE) ? "%.1f °C" : "--- °C", m.outside);
        lv_label_set_text(wxv.tL, t);
        snprintf(t, sizeof(t), (m.meteo_valid & METEO_VALID_HUMIDITY) ? "%.0f %%" : "--- %%", m.humidity);
        lv_label_set_text(wxv.hL, t);
        lv_obj_set_style_text_color(wxv.pL, val_color, LV_PART_MAIN);
        lv_obj_set_style_text_color(wxv.tL, val_color, LV_PART_MAIN);
        lv_obj_set_style_text_color(wxv.hL, val_color, LV_PART_MAIN);
        lv_obj_set_style_text_color(wxv.dL, hasP3 ? (dP3 <= -1.0f ? themed(COLOR_GUST) : (dP3 >= 1.0f ? themed(COLOR_ONLINE) : val_color))
                                                  : themed(COLOR_MUTED),
                                    LV_PART_MAIN);

        // Pattern rules: first match wins. Supporting lines are built only from matched conditions.
        const bool okW = m.meteo_valid & METEO_VALID_TWS;
        const float tws = m.tws, gust = m.gust;
        char sup[3][48];
        int ns = 0;
        const char *prim;
        int sign = 0; // 3 storm red, -1 warning, 1 green, 0 neutral, 2 muted
        const int aDir1 = dDir1 < 0 ? -dDir1 : dDir1;
        const bool s1 = hasP3 && dP3 <= -2.0f;
        const bool s2 = hasH3 && dH3 >= 10.0f;
        const bool s3 = okG && okW && (gust - tws) >= 8.0f;
        const bool s4 = hasD1 && aDir1 >= 25;
        const bool s5 = hasW1 && dW1 >= 4.0f;
        // TEMPORARY UI TEST BEHAVIOR: with synthetic data the assessments are cycled every 20 s.
        // Display only; the history ring buffer and the real rule engine below are not involved.
        struct WxDemo
        {
            const char *head;
            int sign;
            const char *l[3];
        };
        static const WxDemo DEMO[14] = {
            {"NOCH NICHT GENÜGEND DATEN", 2, {"Druckhistorie für 3 h noch nicht vollständig", "", ""}},
            {"KEIN MARKANTES LOKALES WETTERSIGNAL", 0, {"Druck +0.3 hPa / 3 h", "Wind +1.0 kn / 1 h", "Feuchte +2 % / 3 h"}},
            {"DRUCKFALL ERKENNBAR", -1, {"Druck -1.8 hPa / 3 h", "Wind +1.5 kn / 1 h", "Temperatur -0.4 °C / 3 h"}},
            {"STARKER DRUCKFALL", -1, {"Druck -4.6 hPa / 3 h", "Druck -8.9 hPa / 12 h", "Wind +3.2 kn / 1 h"}},
            {"WINDFELD VERSTÄRKT SICH", -1, {"Wind +6.2 kn / 1 h", "Druck -2.1 hPa / 3 h", "BÖE 29.4 kn"}},
            {"LOKALE STURMSIGNALE ERKENNBAR", 3, {"Druck -4.3 hPa / 3 h", "Wind +6.0 kn / 1 h", "Böe +9.4 kn / 1 h"}},
            {"UNRUHIGE LOKALE ENTWICKLUNG", -1, {"Druck -2.4 hPa / 3 h", "Feuchte +13 % / 3 h", "Winddrehung 34° / 1 h"}},
            {"LOKALES MUSTER PASSEND ZU EINER KALTFRONT", -1, {"Druck -2.6 hPa / 3 h", "Wind +4.1 kn / 1 h", "Temperatur -0.2 °C / 3 h"}},
            {"LOKALES MUSTER PASSEND ZU EINEM FRONTDURCHGANG", 0, {"Druck +2.8 hPa seit Minimum", "Temperatur -2.0 °C / 3 h", "Winddrehung 41° / 3 h"}},
            {"WARME UND FEUCHTERE LUFT ERKENNBAR", 0, {"Feuchte +14 % / 3 h", "Temperatur +1.6 °C / 3 h", "Druck -0.8 hPa / 3 h"}},
            {"STARKER DRUCKANSTIEG", 1, {"Druck +4.4 hPa / 3 h", "Wind -1.2 kn / 1 h", "Feuchte -6 % / 3 h"}},
            {"DRUCKANSTIEG UND RUHIGERE ENTWICKLUNG", 1, {"Druck +2.3 hPa / 3 h", "Wind +0.8 kn / 1 h", "Feuchte -4 % / 3 h"}},
            {"WINDSITUATION ENTSPANNT SICH", 1, {"Wind -5.1 kn / 1 h", "Böe -6.3 kn / 1 h", "Druck +0.9 hPa / 3 h"}},
            {"LOKALE ENTWICKLUNG NICHT EINDEUTIG", 0, {"Druck -0.6 hPa / 3 h", "Wind +3.0 kn / 1 h", "Feuchte +8 % / 3 h"}},
        };
        if (simulation_enabled())
        {
            const WxDemo &d = DEMO[(millis() / 20000UL) % 14];
            prim = d.head;
            sign = d.sign;
            for (int i = 0; i < 3 && d.l[i][0] != 0; ++i)
                wx_add(sup, ns, "%s", d.l[i]);
        }
        else        if (!hasP3)
        {
            prim = "NOCH NICHT GENÜGEND DATEN";
            sign = 2;
            wx_add(sup, ns, okP ? "Druckhistorie für 3 h noch nicht vollständig" : "Kein gültiger Luftdruck");
        }
        else if (hasW1 && dP3 <= -4.0f && dW1 >= 5.0f && ((hasG1 && dG1 >= 7.0f) || tws >= 34.0f || (okG && gust >= 41.0f)))
        {
            prim = "LOKALE STURMSIGNALE ERKENNBAR";
            sign = 3;
            wx_add(sup, ns, "Druck %+.1f hPa / 3 h", dP3);
            wx_add(sup, ns, "Wind %+.1f kn / 1 h", dW1);
            if (hasG1 && dG1 >= 7.0f)
                wx_add(sup, ns, "Böe %+.1f kn / 1 h", dG1);
            else if (okG && gust >= 41.0f)
                wx_add(sup, ns, "BÖE %.1f kn", gust);
            else
                wx_add(sup, ns, "Wind %.1f kn aktuell", tws);
        }
        else if (hasW1 && dW1 >= 4.0f && (tws >= 22.0f || (okG && gust >= 28.0f) || dP3 <= -2.0f))
        {
            prim = "WINDFELD VERSTÄRKT SICH";
            sign = -1;
            wx_add(sup, ns, "Wind %+.1f kn / 1 h", dW1);
            if (dP3 <= -2.0f)
                wx_add(sup, ns, "Druck %+.1f hPa / 3 h", dP3);
            if (okG && gust >= 28.0f)
                wx_add(sup, ns, "BÖE %.1f kn", gust);
            if (tws >= 22.0f)
                wx_add(sup, ns, "Wind %.1f kn aktuell", tws);
        }
        else if (static_cast<int>(s1) + s2 + s3 + s4 + s5 >= 3)
        {
            prim = "UNRUHIGE LOKALE ENTWICKLUNG";
            sign = -1;
            if (s1)
                wx_add(sup, ns, "Druck %+.1f hPa / 3 h", dP3);
            if (s2)
                wx_add(sup, ns, "Feuchte %+.0f %% / 3 h", dH3);
            if (s3)
                wx_add(sup, ns, "Böe %+.1f kn über Wind", gust - tws);
            if (s4)
                wx_add(sup, ns, "Winddrehung %d° / 1 h", aDir1);
            if (s5)
                wx_add(sup, ns, "Wind %+.1f kn / 1 h", dW1);
        }
        else if (dP3 <= -2.0f && ((hasW1 && dW1 >= 3.0f) || (hasD1 && dDir1 <= -20)) && hasT3 && dT3 >= -0.5f)
        {
            prim = "LOKALES MUSTER PASSEND ZU EINER KALTFRONT";
            sign = -1;
            wx_add(sup, ns, "Druck %+.1f hPa / 3 h", dP3);
            if (hasW1 && dW1 >= 3.0f)
                wx_add(sup, ns, "Wind %+.1f kn / 1 h", dW1);
            wx_add(sup, ns, "Temperatur %+.1f °C / 3 h", dT3);
            if (hasD1 && dDir1 <= -20)
                wx_add(sup, ns, "Winddrehung %d° / 1 h", aDir1);
        }
        else if (hasMin && hasP6 && (p6 - pmin >= 2.0f) && (m.pressure - pmin >= 1.5f) && pminAge >= 30 &&
                 ((hasT3 && dT3 <= -1.5f) || (hasD3 && dDir3 >= 30)))
        {
            prim = "LOKALES MUSTER PASSEND ZU EINEM FRONTDURCHGANG";
            sign = 0;
            wx_add(sup, ns, "Druck %+.1f hPa seit Minimum", m.pressure - pmin);
            if (hasT3 && dT3 <= -1.5f)
                wx_add(sup, ns, "Temperatur %+.1f °C / 3 h", dT3);
            if (hasD3 && dDir3 >= 30)
                wx_add(sup, ns, "Winddrehung %d° / 3 h", dDir3);
            wx_add(sup, ns, "Druck %+.1f hPa / 3 h", dP3);
        }
        else if (hasH3 && hasT3 && dH3 >= 10.0f && dT3 >= 1.0f && dP3 < 0.0f)
        {
            prim = "WARME UND FEUCHTERE LUFT ERKENNBAR";
            sign = 0;
            wx_add(sup, ns, "Feuchte %+.0f %% / 3 h", dH3);
            wx_add(sup, ns, "Temperatur %+.1f °C / 3 h", dT3);
            wx_add(sup, ns, "Druck %+.1f hPa / 3 h", dP3);
        }
        else if (dP3 <= -4.0f || (hasP12 && dP12 <= -8.0f))
        {
            prim = "STARKER DRUCKFALL";
            sign = -1;
            wx_add(sup, ns, "Druck %+.1f hPa / 3 h", dP3);
            if (hasP12)
                wx_add(sup, ns, "Druck %+.1f hPa / 12 h", dP12);
            if (hasW1)
                wx_add(sup, ns, "Wind %+.1f kn / 1 h", dW1);
        }
        else if (dP3 <= -1.0f)
        {
            prim = "DRUCKFALL ERKENNBAR";
            sign = -1;
            wx_add(sup, ns, "Druck %+.1f hPa / 3 h", dP3);
            if (hasW1)
                wx_add(sup, ns, "Wind %+.1f kn / 1 h", dW1);
            if (hasT3)
                wx_add(sup, ns, "Temperatur %+.1f °C / 3 h", dT3);
        }
        else if (dP3 >= 4.0f)
        {
            prim = "STARKER DRUCKANSTIEG";
            sign = 1;
            wx_add(sup, ns, "Druck %+.1f hPa / 3 h", dP3);
            if (hasW1)
                wx_add(sup, ns, "Wind %+.1f kn / 1 h", dW1);
            if (hasH3)
                wx_add(sup, ns, "Feuchte %+.0f %% / 3 h", dH3);
        }
        else if (dP3 >= 2.0f && hasW1 && dW1 <= 2.0f && hasH3 && dH3 < 10.0f)
        {
            prim = "DRUCKANSTIEG UND RUHIGERE ENTWICKLUNG";
            sign = 1;
            wx_add(sup, ns, "Druck %+.1f hPa / 3 h", dP3);
            wx_add(sup, ns, "Wind %+.1f kn / 1 h", dW1);
            wx_add(sup, ns, "Feuchte %+.0f %% / 3 h", dH3);
        }
        else if (hasW1 && hasG1 && dW1 <= -4.0f && dG1 <= -5.0f)
        {
            prim = "WINDSITUATION ENTSPANNT SICH";
            sign = 1;
            wx_add(sup, ns, "Wind %+.1f kn / 1 h", dW1);
            wx_add(sup, ns, "Böe %+.1f kn / 1 h", dG1);
            wx_add(sup, ns, "Druck %+.1f hPa / 3 h", dP3);
        }
        else
        {
            const bool stable = hasW1 && hasH3 && dP3 > -1.0f && dP3 < 1.0f && dW1 > -4.0f && dW1 < 4.0f &&
                                dH3 > -10.0f && dH3 < 10.0f;
            prim = stable ? "KEIN MARKANTES LOKALES WETTERSIGNAL" : "LOKALE ENTWICKLUNG NICHT EINDEUTIG";
            wx_add(sup, ns, "Druck %+.1f hPa / 3 h", dP3);
            if (hasW1)
                wx_add(sup, ns, "Wind %+.1f kn / 1 h", dW1);
            if (hasH3)
                wx_add(sup, ns, "Feuchte %+.0f %% / 3 h", dH3);
        }
        lv_label_set_text(wxv.primL, prim);
        lv_obj_set_style_text_color(wxv.primL,
                                    sign == 3    ? themed(COLOR_GUST)
                                    : sign == 1  ? themed(COLOR_ONLINE)
                                    : sign == -1 ? themed(COLOR_GUST)
                                    : sign == 2  ? themed(COLOR_MUTED)
                                                 : themed(COLOR_TEXT),
                                    LV_PART_MAIN);
        for (int i = 0; i < 3; ++i)
        {
            if (i < ns)
            {
                snprintf(t, sizeof(t), "- %s", sup[i]);
                lv_label_set_text(wxv.obsL[i], t);
            }
            else
                lv_label_set_text(wxv.obsL[i], "");
        }
    }

    static bool environment_value(const AppValue<float> &field, ValueUnit unit, float &value)
    {
        return field.try_get(value) && field.metadata().unit == unit && isfinite(value);
    }

    static const char *environment_quality_text(ValueValidity validity)
    {
        switch (validity)
        {
        case ValueValidity::Valid: return "";
        case ValueValidity::Unavailable: return "nicht verfügbar";
        case ValueValidity::Invalid: return "ungültig";
        case ValueValidity::Stale: return "veraltet";
        default: return "unbekannt";
        }
    }

    static void environment_moon_draw(lv_event_t *event)
    {
        const int phase = environment.moon_phase;
        if (phase <= 0)
            return;
        lv_area_t bounds;
        lv_obj_get_coords(environment.moon_disc, &bounds);
        lv_draw_rect_dsc_t fill;
        lv_draw_rect_dsc_init(&fill);
        fill.bg_color = themed(COLOR_TEXT);
        fill.bg_opa = LV_OPA_COVER;
        const float terminator = cosf(phase * 3.14159265f / 4.0f);
        lv_layer_t *layer = lv_event_get_layer(event);
        // Horizontal chords form the disc and its elliptical terminator.
        for (int y = 2; y < 110; ++y)
        {
            const float offset = y - 55.5f;
            const float edge = sqrtf(54.5f * 54.5f - offset * offset);
            float left = -edge, right = edge;
            if (phase < 4)
                left = terminator * edge;
            else if (phase > 4)
                right = -terminator * edge;
            lv_area_t row = {
                bounds.x1 + 56 + static_cast<int32_t>(ceilf(left)),
                bounds.y1 + y,
                bounds.x1 + 55 + static_cast<int32_t>(floorf(right)),
                bounds.y1 + y};
            if (row.x1 <= row.x2)
                lv_draw_rect(layer, &fill, &row);
        }
    }

    static void environment_draw_roll(float roll, bool valid)
    {
        const lv_color_t value_color = themed(valid ?
            (simulation_enabled() ? COLOR_TEST_DATA : COLOR_TEXT) : COLOR_MUTED);
        char text[96];
        environment.displayed_roll = roll;
        if (valid)
        {
            const long displayed_degrees = lroundf(roll);
            snprintf(text, sizeof(text), "NEIGUNG %ld°%s",
                     displayed_degrees < 0 ? -displayed_degrees : displayed_degrees,
                     displayed_degrees > 0 ? " STB" : (displayed_degrees < 0 ? " BB" : ""));
        }
        else
            snprintf(text, sizeof(text), "NEIGUNG --° (%s)",
                     environment_quality_text(m.roll_degrees.metadata().validity == ValueValidity::Valid ?
                                              ValueValidity::Invalid : m.roll_degrees.metadata().validity));
        lv_label_set_text(environment.roll, text);
        lv_obj_set_style_text_color(environment.roll, value_color, LV_PART_MAIN);
        static const int counts[7] = {11, 5, 2, 3, 5, 4, 2};
        static const lv_point_precise_t shape[7][11] = {
            {{-88, -4}, {-82, 14}, {-66, 34}, {-44, 49}, {-20, 57}, {0, 60},
             {20, 57}, {44, 49}, {66, 34}, {82, 14}, {88, -4}},
            {{-88, -4}, {-58, -12}, {0, -16}, {58, -12}, {88, -4}},
            {{0, -16}, {0, -145}},
            {{-72, -8}, {0, -133}, {72, -8}},
            {{-40, -14}, {-30, -38}, {30, -38}, {40, -14}, {-40, -14}},
            {{-10, 58}, {-7, 84}, {7, 84}, {10, 58}},
            {{-31, -91}, {31, -91}}};
        // Stern view: starboard is on the viewer's right.
        const float angle = valid ? roll * 3.14159265f / 180.0f : 0.0f;
        const float cosine = cosf(angle), sine = sinf(angle);
        for (int i = 0; i < 7; ++i)
        {
            if (!valid)
            {
                lv_obj_add_flag(environment.ship[i], LV_OBJ_FLAG_HIDDEN);
                continue;
            }
            lv_obj_clear_flag(environment.ship[i], LV_OBJ_FLAG_HIDDEN);
            for (int j = 0; j < counts[i]; ++j)
            {
                environment.points[i][j].x = 240 + lroundf(shape[i][j].x * cosine - shape[i][j].y * sine);
                environment.points[i][j].y = 154 + lroundf(shape[i][j].x * sine + shape[i][j].y * cosine);
            }
            lv_line_set_points(environment.ship[i], environment.points[i], counts[i]);
            lv_obj_set_style_line_color(environment.ship[i], value_color, LV_PART_MAIN);
        }
    }

    static void environment_roll_animation(void *, int32_t value)
    {
        environment_draw_roll(value / 1000.0f, true);
    }

    static void environment_refresh()
    {
        if (environment.roll == nullptr)
            return;
        const lv_color_t value_color = themed(simulation_enabled() ? COLOR_TEST_DATA : COLOR_TEXT);
        const AppValue<float> *fields[3] = {&m.wave_height_m, &m.significant_wave_height_m, &m.wave_period_s};
        const ValueUnit units[3] = {ValueUnit::Meters, ValueUnit::Meters, ValueUnit::Seconds};
        char text[96];
        for (int i = 0; i < 3; ++i)
        {
            float value;
            const bool valid = environment_value(*fields[i], units[i], value) &&
                (i == 2 ? value > 0.0f && value <= 6553.4f : value >= 0.0f && value <= 655.34f);
            if (valid)
                snprintf(text, sizeof(text), "%.1f %s", value, i == 2 ? "s" : "m");
            else
                snprintf(text, sizeof(text), "-- %s\n%s", i == 2 ? "s" : "m",
                         environment_quality_text(fields[i]->metadata().validity == ValueValidity::Valid ?
                                                  ValueValidity::Invalid : fields[i]->metadata().validity));
            lv_label_set_text(environment.sea[i], text);
            lv_obj_set_style_text_font(environment.sea[i],
                                      with_latin(valid ? &lv_font_montserrat_32 : &lv_font_montserrat_18),
                                      LV_PART_MAIN);
            lv_obj_set_style_text_color(environment.sea[i], valid ? value_color : themed(COLOR_MUTED),
                                        LV_PART_MAIN);
            lv_obj_align(environment.sea[i], LV_ALIGN_CENTER, 0, 12);
        }

        const char *trend = "Trend nicht verfügbar";
        bool trend_available = false;
        float hs;
        if (m.sea_state_status == SeaStateStatus::Valid &&
            environment_value(m.significant_wave_height_m, ValueUnit::Meters, hs) &&
            hs >= 0.0f && hs <= 655.34f)
        {
            switch (m.sea_state_trend)
            {
            case SeaStateTrend::Increasing: trend = "zunehmend"; trend_available = true; break;
            case SeaStateTrend::Stable: trend = "stabil"; trend_available = true; break;
            case SeaStateTrend::Decreasing: trend = "abnehmend"; trend_available = true; break;
            default: break;
            }
        }
        snprintf(text, sizeof(text), "TREND: %s", trend);
        lv_label_set_text(environment.trend, text);
        lv_obj_set_style_text_color(environment.trend,
                                    trend_available ? value_color : themed(COLOR_MUTED), LV_PART_MAIN);
        const char *status;
        switch (m.sea_state_status)
        {
        case SeaStateStatus::Valid: status = ""; break;
        case SeaStateStatus::NotEnoughData: status = "Noch nicht genügend Daten"; break;
        case SeaStateStatus::Rebuilding: status = "Seegang wird neu aufgebaut"; break;
        case SeaStateStatus::InputStale: status = "Seegangsdaten veraltet"; break;
        case SeaStateStatus::InvalidInput: status = "Seegangsdaten ungültig"; break;
        default: status = "Seegangsstatus unbekannt"; break;
        }
        lv_label_set_text(environment.status, status);

        float roll = 0.0f;
        const bool valid = environment_value(m.roll_degrees, ValueUnit::Degrees, roll) &&
                           roll >= -180.0f && roll <= 180.0f;
        if (!valid || !environment.roll_valid)
        {
            lv_anim_del(&environment, environment_roll_animation);
            environment_draw_roll(roll, valid);
        }
        else if (roll != environment.target_roll)
        {
            // Retarget from the visible angle; the supplied measurement remains unchanged.
            lv_anim_del(&environment, environment_roll_animation);
            lv_anim_t animation;
            lv_anim_init(&animation);
            lv_anim_set_var(&animation, &environment);
            lv_anim_set_values(&animation, lroundf(environment.displayed_roll * 1000.0f),
                               lroundf(roll * 1000.0f));
            lv_anim_set_time(&animation, 160);
            lv_anim_set_path_cb(&animation, lv_anim_path_ease_out);
            lv_anim_set_exec_cb(&animation, environment_roll_animation);
            lv_anim_start(&animation);
        }
        environment.target_roll = roll;
        environment.roll_valid = valid;

        static bool cached = false;
        static int64_t cached_date = -1;
        static float latitude = 0.0f, longitude = 0.0f;
        static SolarTimes solar;
        const bool position_valid = m.position_valid && isfinite(m.latitude_degrees) &&
                                    isfinite(m.longitude_degrees) &&
                                    fabsf(m.latitude_degrees) <= 90.0f &&
                                    fabsf(m.longitude_degrees) <= 180.0f;
        if (m.utc_time_valid && position_valid)
        {
            const int64_t date = m.utc_timestamp_ms / 86400000ULL;
            if (!cached || date != cached_date || fabsf(m.latitude_degrees - latitude) >= 0.01f ||
                fabs(remainder(m.longitude_degrees - longitude, 360.0)) >= 0.01)
            {
                solar = calculate_solar_times(m.utc_timestamp_ms, m.latitude_degrees, m.longitude_degrees);
                cached = true;
                cached_date = date;
                latitude = m.latitude_degrees;
                longitude = m.longitude_degrees;
            }
        }
        const int64_t sun_times[2] = {solar.sunrise_utc_ms, solar.sunset_utc_ms};
        lv_obj_t *sun_labels[2] = {environment.sunrise, environment.sunset};
        for (int i = 0; i < 2; ++i)
        {
            snprintf(text, sizeof(text), "--");
            if (m.utc_time_valid && position_valid && solar.valid)
            {
                if (solar.polar_day || solar.polar_night)
                    snprintf(text, sizeof(text), "%s", solar.polar_day ? "POLARTAG" : "POLARNACHT");
                else
                {
                    const time_t seconds = static_cast<time_t>(sun_times[i] / 1000);
                    struct tm utc = {};
                    if (gmtime_r(&seconds, &utc) != nullptr)
                        strftime(text, sizeof(text), "%H:%M UTC", &utc);
                }
            }
            lv_label_set_text(sun_labels[i], text);
        }
        static uint64_t moon_minute = UINT64_MAX;
        static MoonPhase moon;
        if (m.utc_time_valid && m.utc_timestamp_ms / 60000ULL != moon_minute)
        {
            moon_minute = m.utc_timestamp_ms / 60000ULL;
            moon = calculate_moon_phase(m.utc_timestamp_ms);
        }
        static const char *phase_names[8] = {
            "NEUMOND", "ZUNEHMENDE SICHEL", "ERSTES VIERTEL", "ZUNEHMENDER MOND",
            "VOLLMOND", "ABNEHMENDER MOND", "LETZTES VIERTEL", "ABNEHMENDE SICHEL"};
        lv_label_set_text(environment.moon, m.utc_time_valid && moon.valid ?
                          phase_names[static_cast<int>(moon.phase)] : "--");
        const int phase = m.utc_time_valid && moon.valid ? static_cast<int>(moon.phase) : -1;
        if (phase != environment.moon_phase)
        {
            environment.moon_phase = phase;
            if (phase < 0)
                lv_obj_add_flag(environment.moon_disc, LV_OBJ_FLAG_HIDDEN);
            else
                lv_obj_clear_flag(environment.moon_disc, LV_OBJ_FLAG_HIDDEN);
            lv_obj_invalidate(environment.moon_disc);
        }
    }

    static void show_environment()
    {
        const char *names[3] = {"WELLENHÖHE", "HS", "PERIODE"};
        for (int i = 0; i < 3; ++i)
        {
            lv_obj_t *panel = info_panel(24 + i * 164, 78, 156, 80, names[i], "--", &environment.sea[i]);
            lv_obj_t *heading = lv_obj_get_child(panel, 0);
            lv_obj_set_pos(heading, 6, 8);
            lv_obj_set_width(heading, 144);
            lv_obj_set_style_text_letter_space(heading, -1, LV_PART_MAIN);
            lv_obj_set_style_text_align(heading, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
        }
        environment.trend = mklabel(mainc, "", &lv_font_montserrat_18);
        lv_obj_set_pos(environment.trend, 24, 164);
        environment.status = mklabel(mainc, "", &lv_font_montserrat_18, COLOR_MUTED);
        lv_obj_set_pos(environment.status, 24, 190);

        lv_obj_t *ship = lv_obj_create(mainc);
        lv_obj_set_pos(ship, 24, 218);
        lv_obj_set_size(ship, 484, 304);
        style_panel(ship);
        static const lv_point_precise_t water[2] = {{20, 174}, {460, 174}};
        lv_obj_t *waterline = lv_line_create(ship);
        lv_line_set_points(waterline, water, 2);
        lv_obj_set_style_line_color(waterline, themed(COLOR_MUTED), LV_PART_MAIN);
        lv_obj_set_style_line_width(waterline, 2, LV_PART_MAIN);
        for (int i = 0; i < 7; ++i)
        {
            environment.ship[i] = lv_line_create(ship);
            lv_obj_set_style_line_color(environment.ship[i], themed(COLOR_TEXT), LV_PART_MAIN);
            lv_obj_set_style_line_width(environment.ship[i], i == 3 || i == 6 ? 2 : 4, LV_PART_MAIN);
        }
        environment.roll = mklabel(ship, "NEIGUNG --°", &lv_font_montserrat_24);
        lv_obj_align(environment.roll, LV_ALIGN_BOTTOM_MID, 0, -16);

        lv_obj_t *sky = lv_obj_create(mainc);
        lv_obj_set_pos(sky, 520, 78);
        lv_obj_set_size(sky, 336, 444);
        style_panel(sky);
        lv_obj_set_pos(mklabel(sky, "SONNENAUFGANG", &lv_font_montserrat_22, COLOR_MUTED), 16, 16);
        environment.sunrise = mklabel(sky, "--", &lv_font_montserrat_32);
        lv_obj_set_pos(environment.sunrise, 16, 48);
        lv_obj_set_pos(mklabel(sky, "SONNENUNTERGANG", &lv_font_montserrat_22, COLOR_MUTED), 16, 112);
        environment.sunset = mklabel(sky, "--", &lv_font_montserrat_32);
        lv_obj_set_pos(environment.sunset, 16, 144);
        lv_obj_set_pos(mklabel(sky, "MONDPHASE", &lv_font_montserrat_22, COLOR_MUTED), 16, 224);
        environment.moon = mklabel(sky, "--", &lv_font_montserrat_22);
        lv_obj_set_width(environment.moon, 304);
        lv_label_set_long_mode(environment.moon, LV_LABEL_LONG_WRAP);
        lv_obj_set_pos(environment.moon, 16, 260);
        environment.moon_disc = lv_obj_create(sky);
        lv_obj_remove_style_all(environment.moon_disc);
        lv_obj_set_pos(environment.moon_disc, 112, 316);
        lv_obj_set_size(environment.moon_disc, 112, 112);
        lv_obj_set_style_radius(environment.moon_disc, LV_RADIUS_CIRCLE, LV_PART_MAIN);
        lv_obj_set_style_bg_color(environment.moon_disc, themed(COLOR_BG), LV_PART_MAIN);
        lv_obj_set_style_bg_opa(environment.moon_disc, LV_OPA_COVER, LV_PART_MAIN);
        lv_obj_set_style_border_color(environment.moon_disc, themed(COLOR_MUTED), LV_PART_MAIN);
        lv_obj_set_style_border_width(environment.moon_disc, 1, LV_PART_MAIN);
        lv_obj_clear_flag(environment.moon_disc, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_clear_flag(environment.moon_disc, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_flag(environment.moon_disc, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_event_cb(environment.moon_disc, environment_moon_draw, LV_EVENT_DRAW_MAIN, nullptr);
        environment_refresh();
    }

    static void show_weather(int selected = 0);

    static void environment_tab(lv_event_t *event)
    {
        const int selected = static_cast<int>(reinterpret_cast<intptr_t>(lv_event_get_user_data(event)));
        show_weather(selected);
    }

    static void show_weather(int selected)
    {
        clear_page(false);
        lv_obj_t *tabs[2] = {
            mkbutton(mainc, "UMGEBUNG", 24, 8, 190, 54, environment_tab, 0),
            mkbutton(mainc, "WETTER", 226, 8, 190, 54, environment_tab, 1)};
        for (int i = 0; i < 2; ++i)
            lv_obj_set_style_bg_color(tabs[i],
                                      themed(i == selected ? COLOR_ACTIVE : COLOR_PANEL),
                                      LV_PART_MAIN);
        if (selected == 0)
        {
            show_environment();
            return;
        }
        auto tile = [](int x, int w, int h) {
            lv_obj_t *p = lv_obj_create(mainc);
            lv_obj_set_pos(p, x, 70);
            lv_obj_set_size(p, w, h);
            style_panel(p);
            lv_obj_clear_flag(p, LV_OBJ_FLAG_SCROLLABLE);
            return p;
        };
        lv_obj_t *p1 = tile(24, 330, 130);
        lv_obj_set_pos(mklabel(p1, "LUFTDRUCK", &lv_font_montserrat_18, COLOR_MUTED), 14, 8);
        wxv.pL = mklabel(p1, "---", &lv_font_montserrat_48);
        lv_obj_set_pos(wxv.pL, 14, 32);
        wxv.dL = mklabel(p1, "---", &lv_font_montserrat_24);
        lv_obj_set_pos(wxv.dL, 14, 92);
        lv_obj_t *p2 = tile(366, 200, 130);
        lv_obj_set_pos(mklabel(p2, "AUSSENTEMP.", &lv_font_montserrat_18, COLOR_MUTED), 14, 8);
        wxv.tL = mklabel(p2, "---", &lv_font_montserrat_32);
        lv_obj_set_pos(wxv.tL, 14, 54);
        lv_obj_t *p3 = tile(578, 170, 130);
        lv_obj_set_pos(mklabel(p3, "LUFTFEUCHTE", &lv_font_montserrat_18, COLOR_MUTED), 14, 8);
        wxv.hL = mklabel(p3, "---", &lv_font_montserrat_32);
        lv_obj_set_pos(wxv.hL, 14, 54);

        wxv.main = lv_obj_create(mainc);
        lv_obj_set_pos(wxv.main, 24, 214);
        lv_obj_set_size(wxv.main, 832, 310);
        style_panel(wxv.main);
        lv_obj_clear_flag(wxv.main, LV_OBJ_FLAG_SCROLLABLE);
        wxv.primL = mklabel(wxv.main, "", &lv_font_montserrat_32);
        lv_label_set_long_mode(wxv.primL, LV_LABEL_LONG_WRAP);
        lv_obj_set_pos(wxv.primL, 20, 20);
        for (int i = 0; i < 3; ++i)
        {
            wxv.obsL[i] = mklabel(wxv.main, "", &lv_font_montserrat_24);
            lv_label_set_long_mode(wxv.obsL[i], LV_LABEL_LONG_WRAP);
            lv_obj_set_pos(wxv.obsL[i], 20, 120 + i * 48);
        }
        wxv.footL = mklabel(wxv.main, "LOKALE MUSTERERKENNUNG\nKEINE AMTLICHE WARNUNG ODER VORHERSAGE", &lv_font_montserrat_18, COLOR_MUTED);
        lv_obj_set_pos(wxv.footL, 20, 252);
        weather_layout();
        weather_refresh();
    }

    static float graph_value(int series)
    {
        if (series == 4)
        {
            float wave;
            return environment_value(m.significant_wave_height_m, ValueUnit::Meters, wave) &&
                   wave >= 0.0f && wave <= 3276.7f ? wave : NAN;
        }
        if (!simulation_enabled())
        {
            static const uint8_t bits[4] = {
                METEO_VALID_PRESSURE, METEO_VALID_TWS, METEO_VALID_TWA, METEO_VALID_TEMPERATURE};
            if (!(m.meteo_valid & bits[series]))
                return NAN;
        }
        if (series == 0)
            return m.pressure;
        if (series == 1)
            return m.tws_validity == ValueValidity::Valid ? m.tws : NAN;
        if (series == 3)
            return (m.meteo_valid & METEO_VALID_TEMPERATURE) ? m.outside : NAN;
        return m.twa;
    }

    static void update_graph_tab_selection()
    {
        for (int i = 0; i < 5; ++i)
        {
            if (graphTabs[i] != nullptr)
                lv_obj_set_style_bg_color(graphTabs[i], themed(i == graphSel ? COLOR_ACTIVE : COLOR_PANEL),
                                          LV_PART_MAIN);
        }
    }

    // Labels sit exactly on the chart's div lines: y = top + h*i/(n-1), x = left + w*i/(n-1).
    static void graph_place_labels()
    {
        if (graphChart == nullptr)
            return;
        const int cw = lv_obj_get_width(graphChart) - 2;
        const int ch = GRAPH_CHART_H - 2;
        for (int i = 0; i < 8; ++i)
        {
            if (i >= graphNy)
            {
                lv_obj_add_flag(graphYLab[i], LV_OBJ_FLAG_HIDDEN);
                continue;
            }
            lv_obj_clear_flag(graphYLab[i], LV_OBJ_FLAG_HIDDEN);
            lv_obj_set_pos(graphYLab[i], 8, GRAPH_CHART_Y + 1 + ch * (graphNy - 1 - i) / (graphNy - 1) - 10);
        }
        for (int i = 0; i < 5; ++i)
        {
            if (i >= graphNx)
            {
                lv_obj_add_flag(graphXLab[i], LV_OBJ_FLAG_HIDDEN);
                continue;
            }
            lv_obj_clear_flag(graphXLab[i], LV_OBJ_FLAG_HIDDEN);
            lv_obj_set_pos(graphXLab[i], 70 + 1 + cw * i / (graphNx - 1) - 40, GRAPH_CHART_Y + GRAPH_CHART_H + 4);
        }
    }

    // Fills one chart series from a snapshot (oldest -> newest). Slots without data stay empty.
    // angle: TWA, first/last sample per bucket and a break at the 0/360 wrap.
    // peak: BOE, per-bucket maximum held over its slots so short peaks stay visible.
    // otherwise: minimum and maximum of each bucket in time order.
    static void graph_fill(lv_chart_series_t *ser, const int16_t *snap, int n, bool angle, bool peak, int32_t scale)
    {
        for (int i = 0; i < GRAPH_POINTS; ++i)
            lv_chart_set_value_by_id(graphChart, ser, i, LV_CHART_POINT_NONE);
        int16_t prev = METEO_SNAPSHOT_INVALID;
        if (n <= GRAPH_POINTS / 2)
        {
            const int r = GRAPH_POINTS / n;
            for (int i = 0; i < n; ++i)
            {
                const int16_t v = snap[i];
                if (v == METEO_SNAPSHOT_INVALID)
                {
                    prev = v;
                    continue;
                }
                const int slot = (i + 1) * r - 1;
                if (peak)
                {
                    for (int k = 0; k < r; ++k)
                        lv_chart_set_value_by_id(graphChart, ser, slot - r + 1 + k, v * scale);
                    prev = v;
                    continue;
                }
                const bool join = prev != METEO_SNAPSHOT_INVALID;
                if (join)
                    for (int k = 1; k < r; ++k)
                        lv_chart_set_value_by_id(graphChart, ser, slot - r + k, (prev + (v - prev) * k / r) * scale);
                lv_chart_set_value_by_id(graphChart, ser, slot, v * scale);
                prev = v;
            }
            return;
        }
        const int buckets = GRAPH_POINTS / 2;
        for (int b = 0; b < buckets; ++b)
        {
            const int i0 = b * n / buckets;
            const int i1 = (b + 1) * n / buckets;
            int imin = -1, imax = -1, ifirst = -1, ilast = -1;
            for (int i = i0; i < i1; ++i)
            {
                const int16_t v = snap[i];
                if (v == METEO_SNAPSHOT_INVALID)
                    continue;
                if (ifirst < 0)
                    ifirst = i;
                ilast = i;
                if (imin < 0 || v < snap[imin])
                    imin = i;
                if (imax < 0 || v > snap[imax])
                    imax = i;
            }
            if (ifirst < 0)
            {
                prev = METEO_SNAPSHOT_INVALID;
                continue;
            }
            int idx[2] = {ifirst, ilast};
            if (peak)
            {
                idx[0] = imax;
                idx[1] = imax;
            }
            else if (!angle)
            {
                idx[0] = imin <= imax ? imin : imax;
                idx[1] = imin <= imax ? imax : imin;
            }
            for (int k = 0; k < 2; ++k)
            {
                const int16_t v = snap[idx[k]];
                int32_t out = v * scale;
                prev = v;
                lv_chart_set_value_by_id(graphChart, ser, 2 * b + k, out);
            }
        }
    }
    static void graph_refresh()
    {
        if (graphChart == nullptr || graphSeries == nullptr || graphSeries2 == nullptr)
            return;
        static const char *names[5] = {"BAROMETER", "TWS", "TWA", "AUSSENTEMP.", "WELLE"};
        static const char *units[5] = {"hPa", "kn", "\xC2\xB0", "\xC2\xB0""C", "m"};
        const int s = graphSel;
        const lv_color_t value_color = themed(simulation_enabled() ? COLOR_TEST_DATA : COLOR_TEXT);

        lv_obj_set_style_bg_color(graphChart, themed(COLOR_BG), LV_PART_MAIN);
        lv_obj_set_style_border_color(graphChart, themed(COLOR_BORDER), LV_PART_MAIN);
        lv_obj_set_style_line_color(graphChart, themed(COLOR_BORDER), LV_PART_MAIN);
        lv_chart_set_series_color(graphChart, graphSeries, s == 1 ? themed(COLOR_TWS) : value_color);

        // Snapshot taken under the history lock; scaling, reduction and drawing happen outside it.
        static const uint16_t period_min[4] = {60, 180, 720, 1440};
        static const MeteoField fields[5] = {MeteoField::Pressure, MeteoField::Tws, MeteoField::Twa,
                                              MeteoField::Temperature, MeteoField::Wave};
        const uint16_t n = period_min[graphRangeSel];
        const bool gust_on = s == 1;
        if (gust_on ? !meteo_history_snapshot2(MeteoField::Tws, graphSnap, MeteoField::Gust, graphSnap2, n)
                    : !meteo_history_snapshot(fields[s], n, graphSnap))
            return;
        if (s == 2)
        {
            // Render-only angle unwrapping: each valid sample takes the equivalent angle (+360 k) closest to the
            // previous unwrapped one; a gap restarts the sequence. The stored 0..359 history is not modified.
            int16_t prev_u = METEO_SNAPSHOT_INVALID;
            for (int i = 0; i < n; ++i)
            {
                if (graphSnap[i] == METEO_SNAPSHOT_INVALID)
                {
                    prev_u = METEO_SNAPSHOT_INVALID;
                    continue;
                }
                if (prev_u != METEO_SNAPSHOT_INVALID)
                {
                    int d = (graphSnap[i] - prev_u) % 360;
                    if (d > 180)
                        d -= 360;
                    else if (d < -180)
                        d += 360;
                    graphSnap[i] = static_cast<int16_t>(prev_u + d);
                }
                prev_u = graphSnap[i];
            }
        }
        int16_t mn = 0, mx = 0;
        bool have = meteo_snapshot_minmax(graphSnap, n, mn, mx);
        if (gust_on)
        {
            // The Y range covers the highest valid value of both lines.
            int16_t gl = 0, gh = 0;
            if (meteo_snapshot_minmax(graphSnap2, n, gl, gh))
            {
                if (!have || gh > mx)
                    mx = gh;
                if (!have)
                    mn = gl;
                have = true;
            }
        }
        // Pressure and TWS are stored in tenths already; angles are whole degrees. The chart runs x10.
        const float lo = static_cast<float>(mn) / (s == 2 ? 1.0f : 10.0f);
        const float hi = static_cast<float>(mx) / (s == 2 ? 1.0f : 10.0f);

        // The selected period is the full X scale; nothing is backfilled for the time before the first sample.
        graph_fill(graphSeries, graphSnap, n, s == 2, false, s == 2 ? 10 : 1);
        if (gust_on)
            graph_fill(graphSeries2, graphSnap2, n, false, true, 1);
        else
            for (int i = 0; i < GRAPH_POINTS; ++i)
                lv_chart_set_value_by_id(graphChart, graphSeries2, i, LV_CHART_POINT_NONE);
        lv_chart_set_series_color(graphChart, graphSeries2, themed(COLOR_GUST));
        static const char *xlabels[4][5] = {{"-60 min", "-45 min", "-30 min", "-15 min", "JETZT"},
                                            {"-3 h", "-2 h", "-1 h", "JETZT", ""},
                                            {"-12 h", "-8 h", "-4 h", "JETZT", ""},
                                            {"-24 h", "-16 h", "-8 h", "JETZT", ""}};
        graphNx = graphRangeSel == 0 ? 5 : 4;
        for (int i = 0; i < graphNx; ++i)
            lv_label_set_text(graphXLab[i], xlabels[graphRangeSel][i]);
        // Rounded axis bounds on clean steps; integer labels only.
        int ymin, ymax, step, grid;
        if (s == 2)
        {
            // Local wind-direction trend on the unwrapped series; labels are normalised to 0..359 later.
            float l = have ? lo : 0.0f;
            float h = have ? hi : 0.0f;
            if (h - l < 20.0f)
            {
                const float mid = (l + h) / 2.0f;
                l = mid - 10.0f;
                h = mid + 10.0f;
            }
            static const int twa_steps[10] = {5, 10, 20, 30, 60, 90, 180, 360, 720, 1440};
            for (int i = 0; i < 10; ++i)
            {
                step = twa_steps[i];
                ymin = static_cast<int>(floorf(l / step)) * step;
                ymax = static_cast<int>(ceilf(h / step)) * step;
                if (ymax == ymin)
                    ymax = ymin + step;
                if ((ymax - ymin) / step <= 5)
                    break;
            }
            grid = step;
        }
        else
        {
            // BAROMETER: both ends rounded to 5, 10 ... hPa. TWS: lower bound fixed at 0, upper rounded up to 5, 10, 20, 50 kn.
            const float l = have ? lo : (s == 0 ? 1010.0f : (s == 3 ? 15.0f : 0.0f));
            const float h = have ? hi : (s == 0 ? 1015.0f : (s == 3 ? 20.0f : 5.0f));
            static const int tws_steps[4] = {5, 10, 20, 50};
            // AUSSENTEMP.: both ends rounded on 1, 2, 5, 10 degC steps (negative values supported).
            static const int temp_steps[4] = {1, 2, 5, 10};
            for (int i = 0;; ++i)
            {
                step = s == 0 ? 5 * (i + 1) : (s == 3 ? temp_steps[i < 3 ? i : 3] : tws_steps[i < 3 ? i : 3]);
                if (s == 4)
                    step = i < 4 ? temp_steps[i] : 10 * (i - 2);
                ymin = s == 1 ? 0 : static_cast<int>(floorf(l / step)) * step;
                ymax = static_cast<int>(ceilf(h / step)) * step;
                if (ymax == ymin)
                    ymax = ymin + step;
                if ((s == 3 || s == 4) && ymax - ymin < 2 * step)
                    ymax = ymin + 2 * step;
                const int n = (ymax - ymin) / step;
                if (n <= 5 || (s == 1 && n <= 6) || (step >= 10 && n <= 7))
                    break;
            }
            // A single interval would leave only top and bottom lines: add labelled intermediate lines.
            grid = (ymax - ymin) == step && s != 3 && s != 4 ? step / 5 : step;
        }
        graphNy = (ymax - ymin) / grid + 1;
        lv_chart_set_div_line_count(graphChart, graphNy, graphNx);
        for (int i = 0; i < graphNy; ++i)
        {
            char yt[12];
            if (s == 2)
                snprintf(yt, sizeof(yt), "%03d\xC2\xB0", (((ymin + i * grid) % 360) + 360) % 360);
            else
                snprintf(yt, sizeof(yt), "%d", ymin + i * grid);
            lv_label_set_text(graphYLab[i], yt);
        }        lv_chart_set_range(graphChart, LV_CHART_AXIS_PRIMARY_Y, ymin * 10, ymax * 10);
        lv_chart_refresh(graphChart);

        char text[48];
        lv_label_set_text(graphNameL, names[s]);
        const float cur = graph_value(s);
        if (isnan(cur))
            snprintf(text, sizeof(text), "-- %s", units[s]);
        else
        {
            if (s == 2)
                snprintf(text, sizeof(text), "%03d%s", ((static_cast<int>(lroundf(cur)) % 360) + 360) % 360, units[s]);
            else
                snprintf(text, sizeof(text), "%.1f %s", cur, units[s]);
        }
        if (gust_on)
        {
            // Legend and current values in one: the text colour matches the line colour.
            const lv_font_t *f = with_latin(&lv_font_montserrat_24);
            snprintf(text, sizeof(text), isnan(cur) ? "TWS: -- kn" : "TWS: %.1f kn", cur);
            int16_t g = METEO_SNAPSHOT_INVALID;
            if (!simulation_enabled() && !(m.meteo_valid & METEO_VALID_GUST))
                g = METEO_SNAPSHOT_INVALID;
            else if (!meteo_history_gust_pending(g))
                for (int i = n - 1; i >= n - 10; --i)
                    if (graphSnap2[i] != METEO_SNAPSHOT_INVALID)
                    {
                        g = graphSnap2[i];
                        break;
                    }
            char gtext[32];
            if (g == METEO_SNAPSHOT_INVALID)
                snprintf(gtext, sizeof(gtext), "B\xC3\x96" "E: -- kn");
            else
                snprintf(gtext, sizeof(gtext), "B\xC3\x96" "E: %.1f kn", g / 10.0f);
            lv_label_set_text(graphGustL, gtext);
            lv_obj_set_style_text_font(graphGustL, f, LV_PART_MAIN);
            lv_obj_set_style_text_font(graphValueL, f, LV_PART_MAIN);
            lv_obj_set_style_text_color(graphGustL, themed(COLOR_GUST), LV_PART_MAIN);
            lv_obj_clear_flag(graphGustL, LV_OBJ_FLAG_HIDDEN);
        }
        else
        {
            lv_obj_set_style_text_font(graphValueL, with_latin(&lv_font_montserrat_32), LV_PART_MAIN);
            lv_obj_add_flag(graphGustL, LV_OBJ_FLAG_HIDDEN);
        }
        lv_label_set_text(graphValueL, text);
        lv_obj_set_style_text_color(graphValueL, s == 1 ? themed(COLOR_TWS) : value_color, LV_PART_MAIN);
        lv_obj_align(graphValueL, LV_ALIGN_TOP_RIGHT, -16, 6);
        lv_obj_align_to(graphGustL, graphValueL, LV_ALIGN_OUT_LEFT_MID, -28, 0);

        static const char *ytitles[5] = {"DRUCK [hPa]", "TWS [kn]", "TWA [\xC2\xB0]", "AUSSENTEMP. [\xC2\xB0""C]", "WELLE [m]"};
        lv_label_set_text(graphYTitleL, ytitles[s]);
        graph_place_labels();
        update_graph_tab_selection();
    }

    static void graph_tab(lv_event_t *event)
    {
        graphSel = static_cast<int>(reinterpret_cast<intptr_t>(lv_event_get_user_data(event)));
        graph_refresh();
    }

    static void graph_range_update()
    {
        static const char *range_names[4] = {"1 h", "3 h", "12 h", "24 h"};
        char text[24];
        snprintf(text, sizeof(text), "ZEIT: %s", range_names[graphRangeSel]);
        lv_label_set_text(graphXTitleL, text);
        for (int i = 0; i < 4; ++i)
            lv_obj_set_style_bg_color(graphRangeBtns[i],
                                      themed(i == graphRangeSel ? COLOR_ACTIVE : COLOR_PANEL), LV_PART_MAIN);
    }

    static void graph_range_toggle_cb(lv_event_t *)
    {
        if (lv_obj_has_flag(graphRangePopup, LV_OBJ_FLAG_HIDDEN))
            lv_obj_clear_flag(graphRangePopup, LV_OBJ_FLAG_HIDDEN);
        else
            lv_obj_add_flag(graphRangePopup, LV_OBJ_FLAG_HIDDEN);
    }

    static void graph_range_select_cb(lv_event_t *event)
    {
        graphRangeSel = static_cast<int>(reinterpret_cast<intptr_t>(lv_event_get_user_data(event)));
        graph_range_update();
        lv_obj_add_flag(graphRangePopup, LV_OBJ_FLAG_HIDDEN);
        graph_refresh();
    }

    // Sized from the current Hauptbildschirm width; called on every mainc resize.
    static void graph_layout()
    {
        if (graphBody == nullptr || graphChart == nullptr)
            return;
        const int pw = lv_obj_get_width(mainc) - 48;
        const int chart_w = pw - 70 - 36;
        lv_obj_set_size(graphBody, pw, 432);
        lv_obj_set_size(graphChart, chart_w, GRAPH_CHART_H);
        lv_obj_align(graphValueL, LV_ALIGN_TOP_RIGHT, -16, 6);
        if (graphGustL != nullptr)
            lv_obj_align_to(graphGustL, graphValueL, LV_ALIGN_OUT_LEFT_MID, -28, 0);
        lv_obj_set_pos(graphXBtn, 70 + (chart_w - 170) / 2, 392);
        lv_obj_set_pos(graphRangePopup, 70 + (chart_w - 360) / 2, 332);
        graph_place_labels();
        lv_chart_refresh(graphChart);
    }

    static void mainc_size_cb(lv_event_t *)
    {
        weather_layout();
        graph_layout();
    }

    static void show_graphs()
    {
        clear_page(false);
        graphTabs[0] = mkbutton(mainc, "BAROMETER", 24, 12, 152, 54, graph_tab, 0);
        graphTabs[1] = mkbutton(mainc, "TWS", 184, 12, 152, 54, graph_tab, 1);
        graphTabs[2] = mkbutton(mainc, "TWA", 344, 12, 152, 54, graph_tab, 2);
        graphTabs[3] = mkbutton(mainc, "AUSSENTEMP.", 504, 12, 152, 54, graph_tab, 3);
        graphTabs[4] = mkbutton(mainc, "WELLE", 664, 12, 152, 54, graph_tab, 4);
        graphBody = lv_obj_create(mainc);
        lv_obj_set_pos(graphBody, 24, 86);
        style_panel(graphBody);

        graphNameL = mklabel(graphBody, "", &lv_font_montserrat_24);
        lv_obj_set_pos(graphNameL, 16, 12);
        graphValueL = mklabel(graphBody, "", &lv_font_montserrat_32);
        graphGustL = mklabel(graphBody, "", &lv_font_montserrat_24, COLOR_GUST);
        lv_obj_add_flag(graphGustL, LV_OBJ_FLAG_HIDDEN);
        graphYTitleL = mklabel(graphBody, "", &lv_font_montserrat_18, COLOR_MUTED);
        lv_obj_set_pos(graphYTitleL, 16, 50);


        for (int i = 0; i < 8; ++i)
        {
            graphYLab[i] = mklabel(graphBody, "", &lv_font_montserrat_18, COLOR_MUTED);
            lv_obj_set_width(graphYLab[i], 56);
            lv_obj_set_style_text_align(graphYLab[i], LV_TEXT_ALIGN_RIGHT, LV_PART_MAIN);
            lv_obj_add_flag(graphYLab[i], LV_OBJ_FLAG_HIDDEN);
        }
        for (int i = 0; i < 5; ++i)
        {
            graphXLab[i] = mklabel(graphBody, "", &lv_font_montserrat_18, COLOR_MUTED);
            lv_obj_set_width(graphXLab[i], 80);
            lv_obj_set_style_text_align(graphXLab[i], LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
            lv_obj_add_flag(graphXLab[i], LV_OBJ_FLAG_HIDDEN);
        }

        graphChart = lv_chart_create(graphBody);
        lv_obj_set_pos(graphChart, 70, GRAPH_CHART_Y);
        square(graphChart);
        lv_obj_set_style_bg_opa(graphChart, LV_OPA_COVER, LV_PART_MAIN);
        lv_obj_set_style_border_width(graphChart, 1, LV_PART_MAIN);
        lv_obj_set_style_pad_all(graphChart, 0, LV_PART_MAIN);
        lv_obj_set_style_line_width(graphChart, 1, LV_PART_MAIN);
        lv_obj_set_style_line_width(graphChart, 3, LV_PART_ITEMS);
        lv_obj_set_style_width(graphChart, 0, LV_PART_INDICATOR);
        lv_obj_set_style_height(graphChart, 0, LV_PART_INDICATOR);
        lv_chart_set_type(graphChart, LV_CHART_TYPE_LINE);
        lv_chart_set_point_count(graphChart, GRAPH_POINTS);
        graphSeries = lv_chart_add_series(graphChart, themed(COLOR_TEXT), LV_CHART_AXIS_PRIMARY_Y);
        graphSeries2 = lv_chart_add_series(graphChart, themed(COLOR_GUST), LV_CHART_AXIS_PRIMARY_Y);
        graphXBtn = mkbutton(graphBody, "", 0, 0, 170, 32, graph_range_toggle_cb);
        graphXTitleL = lv_obj_get_child(graphXBtn, 0);
        lv_obj_set_style_text_color(graphXTitleL, themed(COLOR_MUTED), LV_PART_MAIN);
        graphRangePopup = lv_obj_create(graphBody);
        lv_obj_set_size(graphRangePopup, 360, 56);
        style_panel(graphRangePopup);
        lv_obj_add_flag(graphRangePopup, LV_OBJ_FLAG_HIDDEN);
        static const char *range_names[4] = {"1 h", "3 h", "12 h", "24 h"};
        for (int i = 0; i < 4; ++i)
            graphRangeBtns[i] = mkbutton(graphRangePopup, range_names[i], 8 + i * 88, 6, 80, 42,
                                         graph_range_select_cb, i);
        graph_range_update();
        graph_layout();
        graph_refresh();
    }

    static const char *alarm_text(int i);
    static int alarmTabSelected = 0;
    static lv_obj_t *alarmTabs[2] = {nullptr, nullptr};

    static void update_alarm_tab_selection()
    {
        for (int i = 0; i < 2; ++i)
            lv_obj_set_style_bg_color(alarmTabs[i],
                                      themed(i == alarmTabSelected ? COLOR_ACTIVE : COLOR_PANEL),
                                      LV_PART_MAIN);
    }

    // Active alarm list from Model.active / Model.muted; unknown status is never shown as "no alarms".
    static void alarm_active_fill()
    {
        if (alarmBody == nullptr)
            return;
        lv_obj_clean(alarmBody);
        if ((!m.alarm_status_valid && !m.real_alarm_cached) || !m.active)
        {
            lv_obj_t *txt = mklabel(alarmBody,
                                    m.alarm_status_valid ? "KEINE AKTIVEN ALARME" : "ALARMSTATUS NICHT VERFÜGBAR",
                                    &lv_font_montserrat_24,
                                    m.alarm_status_valid ? COLOR_TEXT : COLOR_MUTED);
            lv_obj_center(txt);
            return;
        }
        int row = 0;
        for (int i = 0; i < 5; ++i)
        {
            if (!(m.active & (1 << i)))
                continue;
            const bool acknowledged = m.muted & (1 << i);
            lv_obj_t *name = mklabel(alarmBody, alarm_text(i), &lv_font_montserrat_24,
                                     acknowledged ? COLOR_MUTED : COLOR_TEXT);
            lv_obj_set_pos(name, 24, 24 + row * 64);
            lv_obj_t *state = mklabel(alarmBody, !m.alarm_status_valid ? "VERALTET" : acknowledged ? "QUITTIERT" : "AKTIV", &lv_font_montserrat_24,
                                      acknowledged ? COLOR_MUTED : COLOR_TEXT);
            lv_obj_set_pos(state, 640, 24 + row * 64);
            ++row;
        }
    }

    static void alarm_tab(lv_event_t *event)
    {
        int selected = static_cast<int>(reinterpret_cast<intptr_t>(lv_event_get_user_data(event)));
        alarmTabSelected = selected;
        update_alarm_tab_selection();
        if (selected == 0)
        {
            alarm_active_fill();
            return;
        }
        lv_obj_clean(alarmBody);
        lv_obj_t *txt = mklabel(alarmBody, "ALARMEINTRÄGE: --", &lv_font_montserrat_24, COLOR_MUTED);
        lv_obj_center(txt);
    }

    static void show_alarms()
    {
        clear_page(false);
        page_title("ALARME");
        alarmTabs[0] = mkbutton(mainc, "AKTIVE ALARME", 24, 64, 250, 54, alarm_tab, 0);
        alarmTabs[1] = mkbutton(mainc, "HISTORIE", 286, 64, 190, 54, alarm_tab, 1);
        alarmBody = lv_obj_create(mainc);
        lv_obj_set_pos(alarmBody, 24, 138);
        lv_obj_set_size(alarmBody, 832, 380);
        style_panel(alarmBody);
        alarmTabSelected = 0;
        update_alarm_tab_selection();
        alarm_active_fill();
    }

    static lv_obj_t *settingsTabs[3] = {nullptr, nullptr, nullptr};

    static void update_settings_tab_selection(int selected)
    {
        for (int i = 0; i < 3; ++i)
        {
            if (settingsTabs[i] != nullptr)
                lv_obj_set_style_bg_color(settingsTabs[i],
                                          themed(i == selected ? COLOR_ACTIVE : COLOR_PANEL),
                                          LV_PART_MAIN);
        }
    }

    static lv_obj_t *backlightModeButtons[3] = {nullptr, nullptr, nullptr};
    static void update_backlight_mode_selection()
    {
        const BacklightMode stored_mode = backlight_mode();
        const int current = static_cast<int>(stored_mode);
        for (int i = 0; i < 3; ++i)
        {
            if (backlightModeButtons[i] != nullptr)
                lv_obj_set_style_bg_color(backlightModeButtons[i],
                                          themed(i == current ? COLOR_ACTIVE : COLOR_PANEL),
                                          LV_PART_MAIN);
        }
    }

    static void backlight_mode_select_cb(lv_event_t *event)
    {
        const int selected = static_cast<int>(reinterpret_cast<intptr_t>(lv_event_get_user_data(event)));
        if (selected == static_cast<int>(BacklightMode::On) || selected == static_cast<int>(BacklightMode::Auto))
            backlight_set_mode(static_cast<BacklightMode>(selected));
        update_backlight_mode_selection();
    }

    static void update_theme_selection()
    {
        for (int i = 0; i < 3; ++i)
        {
            if (themeButtons[i] != nullptr)
                lv_obj_set_style_bg_color(themeButtons[i],
                                          themed(i == static_cast<int>(display_mode) ? COLOR_ACTIVE : COLOR_PANEL),
                                          LV_PART_MAIN);
        }
    }

    static bool remap_color(lv_color_t in, bool to_night, lv_color_t &out)
    {
        const uint32_t value = lv_color_to_u32(in) & 0xFFFFFF;
        for (const ThemePair &pair : THEME_MAP)
        {
            if (value == (to_night ? pair.day : pair.night))
            {
                out = lv_color_hex(to_night ? pair.night : pair.day);
                return true;
            }
        }
        return false;
    }

    static void remap_tree(lv_obj_t *obj, bool to_night)
    {
        if (obj == alarmc)
            return;
        lv_color_t out;
        if (remap_color(lv_obj_get_style_bg_color(obj, LV_PART_MAIN), to_night, out))
            lv_obj_set_style_bg_color(obj, out, LV_PART_MAIN);
        if (remap_color(lv_obj_get_style_border_color(obj, LV_PART_MAIN), to_night, out))
            lv_obj_set_style_border_color(obj, out, LV_PART_MAIN);
        if (remap_color(lv_obj_get_style_text_color(obj, LV_PART_MAIN), to_night, out))
            lv_obj_set_style_text_color(obj, out, LV_PART_MAIN);
        if (remap_color(lv_obj_get_style_line_color(obj, LV_PART_MAIN), to_night, out))
            lv_obj_set_style_line_color(obj, out, LV_PART_MAIN);
        const uint32_t count = lv_obj_get_child_count(obj);
        for (uint32_t i = 0; i < count; ++i)
            remap_tree(lv_obj_get_child(obj, i), to_night);
    }

    // Colors only: never touches brightness, backlight mode, PWM, timeout or wake.
    static void apply_theme(bool night)
    {
        if (night == night_theme)
            return;
        night_theme = night;
        remap_tree(screen, night);
        style_rpm_gauge();
        update_status_indicators();
        update_time_display();
        update_page_values();
        graph_refresh();
        weather_refresh();
        update_theme_selection();
    }

    static void update_auto_theme(bool force = false)
    {
        if (display_mode != DisplayMode::Auto)
            return;
        static bool checked = false;
        static uint32_t last_check_ms = 0;
        const uint32_t now = millis();
        if (!force && checked && now - last_check_ms < 1000U)
            return;
        checked = true;
        last_check_ms = now;
        if (!m.position_valid || !m.utc_time_valid ||
            !isfinite(m.latitude_degrees) || !isfinite(m.longitude_degrees) ||
            m.latitude_degrees < -90.0f || m.latitude_degrees > 90.0f ||
            m.longitude_degrees < -180.0f || m.longitude_degrees > 180.0f ||
            m.utc_timestamp_ms > 253402300799999ULL)
            return;

        constexpr int64_t day_ms = 86400000;
        constexpr int64_t margin_ms = 30 * 60000;
        const int64_t utc = static_cast<int64_t>(m.utc_timestamp_ms);
        const int64_t date = utc / day_ms;
        static int64_t cached_date = -1;
        static double cached_latitude = 0.0, cached_longitude = 0.0;
        static SolarTimes times[3];
        const double longitude_delta = fabs(remainder(m.longitude_degrees - cached_longitude, 360.0));
        if (date != cached_date || fabs(m.latitude_degrees - cached_latitude) >= 0.01 ||
            longitude_delta >= 0.01)
        {
            cached_date = date;
            cached_latitude = m.latitude_degrees;
            cached_longitude = m.longitude_degrees;
            // Adjacent solar days cover UTC-midnight crossings, including the date line.
            for (int i = 0; i < 3; ++i)
            {
                const int64_t midnight = (date + i - 1) * day_ms;
                times[i] = midnight < 0 ? SolarTimes{} :
                    calculate_solar_times(static_cast<uint64_t>(midnight), cached_latitude, cached_longitude);
            }
        }
        const int64_t solar_date = static_cast<int64_t>(floor(
            (static_cast<double>(utc) + cached_longitude * 240000.0) / day_ms));
        const SolarTimes &today = times[static_cast<int>(solar_date - date + 1)];
        if (!today.valid)
            return;
        bool day = today.polar_day;
        if (!today.polar_day && !today.polar_night)
        {
            for (const SolarTimes &time : times)
            {
                if (time.valid && !time.polar_day && !time.polar_night &&
                    utc >= time.sunrise_utc_ms - margin_ms && utc < time.sunset_utc_ms + margin_ms)
                    day = true;
            }
        }
        if (night_theme != !day)
            apply_theme(!day);
    }

    static void theme_select_cb(lv_event_t *event)
    {
        const int selected = static_cast<int>(reinterpret_cast<intptr_t>(lv_event_get_user_data(event)));
        display_mode = static_cast<DisplayMode>(selected);
        if (display_mode == DisplayMode::Auto)
            update_auto_theme(true);
        else
            apply_theme(display_mode == DisplayMode::Night);
        update_theme_selection();
    }

    // TEMPORARY DIAGNOSTIC: PWM direction test, no NVS, no persistence.
    static int testBrightness = 100;
    static lv_obj_t *testValueLabel = nullptr;

    static void test_brightness_refresh(bool apply)
    {
        if (apply)
            backlight_test_pwm(static_cast<uint8_t>(testBrightness));
        char buf[40];
        if (testValueLabel)
        {
            snprintf(buf, sizeof(buf), "%d %%", testBrightness);
            lv_label_set_text(testValueLabel, buf);
        }
    }

    static void test_brightness_cb(lv_event_t *event)
    {
        const int delta = static_cast<int>(reinterpret_cast<intptr_t>(lv_event_get_user_data(event)));
        int v = testBrightness + delta;
        if (v < 10)
            v = 10;
        if (v > 100)
            v = 100;
        testBrightness = v;
        test_brightness_refresh(true);
    }

    static lv_obj_t *display_adjust_row(int y, int minus_x, int btn_w, int btn_h, int value_w,
                                        const char *value_text)
    {
        mkbutton(settingsBody, "-", minus_x, y, btn_w, btn_h, test_brightness_cb, -10);
        lv_obj_t *value = mklabel(settingsBody, value_text, &lv_font_montserrat_32);
        lv_obj_set_width(value, value_w);
        lv_obj_set_style_text_align(value, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
        lv_obj_set_pos(value, minus_x + btn_w, y + (btn_h - 36) / 2);
        mkbutton(settingsBody, "+", minus_x + btn_w + value_w, y, btn_w, btn_h, test_brightness_cb, 10);
        return value;
    }

    static void build_display_tab()
    {
        lv_obj_t *heading = mklabel(settingsBody, "HELLIGKEIT", &lv_font_montserrat_22, COLOR_MUTED);
        lv_obj_set_pos(heading, 24, 10);
        testValueLabel = display_adjust_row(40, 24, 150, 54, 196, "100 %");
        test_brightness_refresh(false);

        heading = mklabel(settingsBody, "MODUS", &lv_font_montserrat_22, COLOR_MUTED);
        lv_obj_set_pos(heading, 24, 112);
        const char *names[3] = {nullptr, "IMMER AN", "AUTOMATISCH AUS"};
        for (int i = 1; i < 3; ++i)
        {
            backlightModeButtons[i] = mkbutton(settingsBody, names[i], 24 + (i - 1) * 256, 142, 240, 54,
                                               backlight_mode_select_cb, i);
        }

        heading = mklabel(settingsBody, "DARSTELLUNG", &lv_font_montserrat_22, COLOR_MUTED);
        lv_obj_set_pos(heading, 24, 214);
        themeButtons[0] = mkbutton(settingsBody, "TAG", 24, 244, 154, 54, theme_select_cb, 0);
        themeButtons[1] = mkbutton(settingsBody, "NACHT", 195, 244, 154, 54, theme_select_cb, 1);
        themeButtons[2] = mkbutton(settingsBody, "AUTO", 366, 244, 154, 54, theme_select_cb, 2);
        update_theme_selection();
        update_backlight_mode_selection();
    }

    static void build_ship_tab();

    // Navigation placeholders only: no calibration, values, storage or HALMET communication.
    static void service_back_cb(lv_event_t *)
    {
        calibration_leave();
        lv_obj_clean(settingsBody);
        build_ship_tab();
    }

    // Motor hours: DISPLAY-local NVS namespace "motor", key "hours". Temporary phase, no HALMET interaction.
    static double motorHours = 0.0;
    static bool motorLoaded = false;
    static uint32_t motorLastMs = 0;
    static bool motorHasLast = false;
    static double motorUnsaved = 0.0;
    static bool motorDirty = false;
    static float motorEdit = 0.0f;
    static lv_obj_t *motorValueL = nullptr;

    static lv_obj_t *motorStatusL = nullptr;
    static bool motorWasRunning = false;

    static double motor_hours_value()
    {
        return simulation_enabled() ? motorHours : m.hours;
    }

    static bool motor_save()
    {
        Preferences pr;
        if (!pr.begin("motor", false))
            return false;
        const size_t written = pr.putFloat("hours", static_cast<float>(motorHours));
        pr.end();
        if (written == 0)
            return false;
        motorUnsaved = 0.0;
        return true;
    }

    static void motor_load()
    {
        if (!simulation_enabled()) return;
        if (motorLoaded)
            return;
        motorLoaded = true;
        Preferences pr;
        if (!pr.begin("motor", true))
            return;
        motorHours = pr.getFloat("hours", 0.0f);
        pr.end();
    }

    static void motor_refresh()
    {
        if (motorValueL == nullptr || !lv_obj_is_valid(motorValueL))
            return;
        char text[24];
        snprintf(text, sizeof(text), !simulation_enabled() && !motorDirty && !isfinite(m.hours) ? "-- h" : "%.1f h",
                 motorDirty ? static_cast<double>(motorEdit) : motor_hours_value());
        lv_label_set_text(motorValueL, text);
    }

    // Counts real elapsed time only while valid RPM > 0.
    static void motor_update()
    {
        if (!simulation_enabled()) { motor_refresh(); return; }
        motor_load();
        const uint32_t now = millis();
        const bool running = isfinite(m.rpm) && m.rpm > 0.0f;
        if (motorWasRunning && !running && motorUnsaved > 0.0)
            motor_save();
        motorWasRunning = running;
        if (motorHasLast && running)
        {
            uint32_t dt = now - motorLastMs;
            if (dt > 5000)
                dt = 5000;
            const double add = dt / 3600000.0;
            motorHours += add;
            motorUnsaved += add;
            if (motorUnsaved >= 0.1)
                motor_save();
        }
        motorLastMs = now;
        motorHasLast = true;
        motor_refresh();
    }

    static void motor_step_cb(lv_event_t *event)
    {
        static const int steps[6] = {-100, -10, -1, 1, 10, 100};
        const int i = static_cast<int>(reinterpret_cast<intptr_t>(lv_event_get_user_data(event)));
        if (!motorDirty)
        {
            motorDirty = true;
            motorEdit = static_cast<float>(motor_hours_value());
            if (!isfinite(motorEdit)) motorEdit=0;
        }
        motorEdit += steps[i];
        if (motorEdit < 0.0f)
            motorEdit = 0.0f;
        if (motorEdit > 99999.0f)
            motorEdit = 99999.0f;
        motor_refresh();
    }

    static void motor_leave_timer_cb(lv_timer_t *)
    {
        if (motorValueL != nullptr && lv_obj_is_valid(motorValueL))
            service_back_cb(nullptr);
    }

    static void motor_apply_cb(lv_event_t *)
    {
        if (!simulation_enabled())
        {
            const float proposed=motorDirty?motorEdit:m.hours;
            uint32_t argument=0;
            if (encode_command_quantity(proposed,100.0,argument) &&
                request_command(Command::Hours,argument))
                lv_label_set_text(motorStatusL, "HALMET: ERGEBNIS AUSSTEHEND");
            else lv_label_set_text(motorStatusL,"HALMET: BEFEHL NICHT MÖGLICH");
            return;
        }
        const double previous = motorHours;
        if (motorDirty)
            motorHours = motorEdit;
        const bool ok = motor_save();
        if (!ok)
            motorHours = previous;
        else
            motorDirty = false;
        motor_refresh();
        if (motorStatusL != nullptr && lv_obj_is_valid(motorStatusL))
        {
            lv_label_set_text(motorStatusL, ok ? "GESPEICHERT" : "SPEICHERN FEHLGESCHLAGEN");
            lv_obj_set_style_text_color(motorStatusL, lv_color_hex(ok ? 0x4CAF50 : 0xFF5252), LV_PART_MAIN);
        }
        if (ok)
            lv_timer_set_repeat_count(lv_timer_create(motor_leave_timer_cb, 1200, nullptr), 1);
    }
    static void motor_page()
    {
        calibration_page=3;
        motor_load();
        motorDirty = false;
        lv_obj_set_pos(mklabel(settingsBody, "MOTORSTUNDEN", &lv_font_montserrat_22, COLOR_MUTED), 24, 10);
        lv_obj_set_pos(mklabel(settingsBody, "Aktueller Wert", &lv_font_montserrat_22), 24, 50);
        motorValueL = mklabel(settingsBody, "", &lv_font_montserrat_48);
        lv_obj_set_pos(motorValueL, 24, 84);
        static const char *names[6] = {"-100", "-10", "-1", "+1", "+10", "+100"};
        for (int i = 0; i < 6; ++i)
            mkbutton(settingsBody, names[i], 24 + i * 132, 150, 120, 70, motor_step_cb, i);
        motorStatusL = mklabel(settingsBody, "", &lv_font_montserrat_22);
        lv_obj_set_pos(motorStatusL, 24, 240);
        mkbutton(settingsBody, "ÜBERNEHMEN", 24, 300, 240, 54, motor_apply_cb);
        mkbutton(settingsBody, "ZURÜCK", 280, 300, 240, 54, service_back_cb);
        motor_refresh();
    }
    // RPM calibration factor: temporary DISPLAY-local NVS (namespace "rpmcal", key "factor"); only the factor is stored.
    // Ownership belongs to HALMET later. Applied to m.rpm in ui_set_model so every RPM presentation uses it.
    static float rpmFactor = 1.0f;
    static bool rpmLoaded = false;
    static float rpmRaw = 0.0f;
    static int rpmMode = 0; // 0 = FAKTOR, 1 = REFERENZ
    static float rpmEditFactor = 1.0f;
    static float rpmEditRef = 0.0f;
    static lv_obj_t *rpmInfoL[3] = {nullptr, nullptr, nullptr};
    static lv_obj_t *rpmStatusL = nullptr;

    static void rpm_load()
    {
        if (!simulation_enabled()) return;
        if (rpmLoaded)
            return;
        rpmLoaded = true;
        Preferences pr;
        if (!pr.begin("rpmcal", true))
            return;
        const float f = pr.getFloat("factor", 1.0f);
        pr.end();
        if (f > 0.0f)
            rpmFactor = f;
    }

    static float rpm_pending_factor(bool &valid)
    {
        valid = true;
        if (rpmMode == 0)
            return rpmEditFactor;
        if (!(rpmRaw > 0.0f))
        {
            valid = false;
            return rpmFactor;
        }
        return rpmEditRef / rpmRaw;
    }

    static void rpm_refresh()
    {
        if (rpmInfoL[0] == nullptr || !lv_obj_is_valid(rpmInfoL[0]))
            return;
        char text[64];
        if (!simulation_enabled())
        {
            float factor=NAN,raw=NAN;
            m.rpm_factor.try_get(factor);m.raw_rpm.try_get(raw);
            rpmFactor=factor;rpmRaw=raw;
            snprintf(text,sizeof(text),isfinite(raw)?"Rohdrehzahl: %.0f":"Rohdrehzahl: --",raw);
            lv_label_set_text(rpmInfoL[0],text);
            snprintf(text,sizeof(text),isfinite(m.rpm)?"Angezeigt: %.0f":"Angezeigt: --",m.rpm);
            lv_label_set_text(rpmInfoL[1],text);
            char confirmed[20];
            if(isfinite(factor))snprintf(confirmed,sizeof(confirmed),"%.3f",factor);
            else snprintf(confirmed,sizeof(confirmed),"--");
            if (rpmMode==0) snprintf(text,sizeof(text),"Faktor: %s     Neu: %.3f",confirmed,rpmEditFactor);
            else snprintf(text,sizeof(text),"Faktor: %s     Referenz: %.0f",confirmed,rpmEditRef);
            lv_label_set_text(rpmInfoL[2],text);
            return;
        }
        snprintf(text, sizeof(text), "Rohdrehzahl: %.0f", rpmRaw);
        lv_label_set_text(rpmInfoL[0], text);
        snprintf(text, sizeof(text), "Angezeigt: %.0f", rpmRaw * rpmFactor);
        lv_label_set_text(rpmInfoL[1], text);
        bool valid = true;
        const float pending = rpm_pending_factor(valid);
        if (valid)
            snprintf(text, sizeof(text), "Faktor: %.3f     Neu: %.3f", rpmFactor, pending);
        else
            snprintf(text, sizeof(text), "Faktor: %.3f     Neu: ---", rpmFactor);
        lv_label_set_text(rpmInfoL[2], text);
    }

    static void rpm_page();

    static lv_obj_t *rpmDlg = nullptr;
    static lv_obj_t *rpmDlgTa = nullptr;

    static void rpm_dlg_close()
    {
        if (rpmDlg != nullptr && lv_obj_is_valid(rpmDlg))
            lv_obj_delete(rpmDlg);
        rpmDlg = nullptr;
        rpmDlgTa = nullptr;
    }

    static void rpm_dlg_cancel_cb(lv_event_t *)
    {
        rpm_dlg_close();
    }

    static void rpm_dlg_ok_cb(lv_event_t *)
    {
        if (rpmDlgTa != nullptr)
        {
            const char *txt = lv_textarea_get_text(rpmDlgTa);
            if (rpmMode == 0)
            {
                const float v = strtof(txt, nullptr);
                if (v > 0.0f)
                    rpmEditFactor = v;
            }
            else
            {
                const long v = strtol(txt, nullptr, 10);
                if (v >= 0)
                    rpmEditRef = static_cast<float>(v);
            }
        }
        rpm_dlg_close();
        rpm_refresh();
    }

    // Modal numeric entry: decimal for FAKTOR, integer for REFERENZ.
    static void rpm_dlg_open()
    {
        rpm_dlg_close();
        rpmDlg = lv_obj_create(settingsBody);
        lv_obj_set_pos(rpmDlg, 0, 0);
        lv_obj_set_size(rpmDlg, 808, 352);
        style_panel(rpmDlg);
        lv_obj_set_style_border_color(rpmDlg, themed(COLOR_TEXT), LV_PART_MAIN);
        lv_obj_set_style_border_width(rpmDlg, 2, LV_PART_MAIN);
        lv_obj_clear_flag(rpmDlg, LV_OBJ_FLAG_SCROLLABLE);

        lv_obj_set_pos(mklabel(rpmDlg, rpmMode == 0 ? "FAKTOR" : "REFERENZDREHZAHL", &lv_font_montserrat_22,
                               COLOR_MUTED),
                       16, 14);
        rpmDlgTa = lv_textarea_create(rpmDlg);
        lv_obj_set_pos(rpmDlgTa, 16, 48);
        lv_obj_set_size(rpmDlgTa, 330, 56);
        lv_textarea_set_one_line(rpmDlgTa, true);
        lv_textarea_set_accepted_chars(rpmDlgTa, rpmMode == 0 ? "0123456789." : "0123456789");
        lv_textarea_set_max_length(rpmDlgTa, rpmMode == 0 ? 10 : 6);
        lv_obj_set_style_radius(rpmDlgTa, 0, LV_PART_MAIN);
        lv_obj_set_style_bg_color(rpmDlgTa, themed(COLOR_BG), LV_PART_MAIN);
        lv_obj_set_style_text_color(rpmDlgTa, themed(COLOR_TEXT), LV_PART_MAIN);
        lv_obj_set_style_text_font(rpmDlgTa, &lv_font_montserrat_32, LV_PART_MAIN);
        lv_obj_set_style_border_color(rpmDlgTa, themed(COLOR_BORDER), LV_PART_MAIN);
        char text[24];
        if (rpmMode == 0)
            snprintf(text, sizeof(text), "%.3f", rpmEditFactor);
        else
            snprintf(text, sizeof(text), "%ld", static_cast<long>(rpmEditRef));
        lv_textarea_set_text(rpmDlgTa, text);

        mkbutton(rpmDlg, "OK", 380, 48, 190, 56, rpm_dlg_ok_cb);
        mkbutton(rpmDlg, "ABBRECHEN", 586, 48, 206, 56, rpm_dlg_cancel_cb);

        lv_obj_t *kb = lv_keyboard_create(rpmDlg);
        lv_keyboard_set_mode(kb, LV_KEYBOARD_MODE_NUMBER);
        lv_keyboard_set_textarea(kb, rpmDlgTa);
        lv_obj_align(kb, LV_ALIGN_TOP_LEFT, 16, 118);
        lv_obj_set_size(kb, 776, 222);
        lv_obj_set_style_radius(kb, 0, LV_PART_MAIN);
        lv_obj_set_style_bg_color(kb, themed(COLOR_PANEL), LV_PART_MAIN);
        lv_obj_set_style_bg_color(kb, themed(COLOR_ACTIVE), LV_PART_ITEMS);
        lv_obj_set_style_text_color(kb, themed(COLOR_TEXT), LV_PART_ITEMS);
        lv_obj_set_style_text_font(kb, &lv_font_montserrat_28, LV_PART_ITEMS);
        lv_obj_set_style_radius(kb, 0, LV_PART_ITEMS);
        lv_obj_add_event_cb(kb, rpm_dlg_ok_cb, LV_EVENT_READY, nullptr);
        lv_obj_add_event_cb(kb, rpm_dlg_cancel_cb, LV_EVENT_CANCEL, nullptr);
    }

    static void rpm_mode_cb(lv_event_t *event)
    {
        rpmMode = static_cast<int>(reinterpret_cast<intptr_t>(lv_event_get_user_data(event)));
        rpmDlg = nullptr;
        rpmDlgTa = nullptr;
        lv_obj_clean(settingsBody);
        rpm_page();
        rpm_dlg_open();
    }
    static void rpm_apply_cb(lv_event_t *)
    {
        if (!simulation_enabled())
        {
            uint32_t argument=0;
            bool valid=rpmMode==0 ? isfinite(rpmEditFactor)&&rpmEditFactor>0 :
                rpmEditRef>0&&encode_command_quantity(rpmEditRef,10.0,argument);
            if(rpmMode==0&&valid)argument=modbus_float_bits(rpmEditFactor);
            bool submitted=valid&&request_command(rpmMode==0?Command::RpmFactor:Command::RpmReference,argument);
            lv_label_set_text(rpmStatusL,submitted?"HALMET: ERGEBNIS AUSSTEHEND":"HALMET: BEFEHL NICHT MÖGLICH");
            return;
        }
        bool valid = true;
        const float f = rpm_pending_factor(valid);
        const char *msg = "GESPEICHERT";
        bool ok = false;
        if (!valid)
            msg = "KEINE ROHDREHZAHL";
        else if (!(f > 0.0f))
            msg = "FAKTOR MUSS GROESSER 0 SEIN";
        else
        {
            Preferences pr;
            if (pr.begin("rpmcal", false))
            {
                ok = pr.putFloat("factor", f) != 0;
                pr.end();
            }
            if (ok)
            {
                rpmFactor = f;
                rpmEditFactor = f;
            }
            else
                msg = "SPEICHERN FEHLGESCHLAGEN";
        }
        if (rpmStatusL != nullptr && lv_obj_is_valid(rpmStatusL))
        {
            lv_label_set_text(rpmStatusL, msg);
            lv_obj_set_style_text_color(rpmStatusL, lv_color_hex(ok ? 0x4CAF50 : 0xFF5252), LV_PART_MAIN);
        }
        rpm_refresh();
    }

    static void rpm_page()
    {
        rpm_load();
        lv_obj_set_pos(mklabel(settingsBody, "DREHZAHL", &lv_font_montserrat_22, COLOR_MUTED), 24, 6);
        mkbutton(settingsBody, "FAKTOR", 24, 36, 240, 46, rpm_mode_cb, 0);
        mkbutton(settingsBody, "REFERENZDREHZAHL", 280, 36, 240, 46, rpm_mode_cb, 1);
        for (int i = 0; i < 3; ++i)
        {
            rpmInfoL[i] = mklabel(settingsBody, "", &lv_font_montserrat_22);
            lv_obj_set_pos(rpmInfoL[i], 24, 94 + i * 30);
        }
        lv_obj_set_pos(mklabel(settingsBody, rpmMode == 0 ? "Faktor einstellen" : "Referenzdrehzahl (Ist-Wert)",
                               &lv_font_montserrat_22, COLOR_MUTED),
                       24, 186);
        rpmStatusL = mklabel(settingsBody, "", &lv_font_montserrat_22);
        lv_obj_set_pos(rpmStatusL, 540, 312);
        mkbutton(settingsBody, "ÜBERNEHMEN", 24, 300, 240, 54, rpm_apply_cb);
        mkbutton(settingsBody, "ZURÜCK", 280, 300, 240, 54, service_back_cb);
        rpm_refresh();
    }

    static void rpm_open()
    {
        calibration_page=2;
        set_calibration_pages(false,true);
        rpm_load();
        if (!simulation_enabled())
        {
            float factor=NAN;
            rpmFactor=m.rpm_factor.try_get(factor)?factor:NAN;
        }
        rpmMode = 0;
        rpmEditFactor = simulation_enabled()?rpmFactor:(isfinite(rpmFactor)?rpmFactor:0.0f);
        rpmEditRef = simulation_enabled()?static_cast<float>(static_cast<int>(rpmRaw*rpmFactor+0.5f)):
                     (isfinite(m.rpm)?m.rpm:0.0f);
        rpmDlg = nullptr;
        rpmDlgTa = nullptr;
        rpm_page();
    }
    // Water tank four-point calibration: UI and sensor-independent curve logic only.
    // Session data and the accepted data set live in RAM only (no persistence, no HALMET link yet).
    // wt_read_raw() is the single connection point for the future real raw sensor value.
    static int wtCap = 150;
    static int wtStep = 0; // 0..3 = point being captured, 4 = summary
    static float wtRaw[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    static const char *wtMsg = nullptr;
    static bool wtMsgOk = false;
    static lv_obj_t *wtDlg = nullptr;
    static lv_obj_t *wtDlgTa = nullptr;
    struct WtCal
    {
        bool valid;
        int cap;
        float raw[4];
    };
    static WtCal wtCal = {false, 0, {0.0f, 0.0f, 0.0f, 0.0f}};

    static bool wt_read_raw(float &raw)
    {
        (void)raw;
        return false; // no real raw fresh-water sensor value exists yet
    }

    static int wt_target(int i, int cap)
    {
        const int t[4] = {cap, cap - 40, cap - 80, 0};
        return t[i];
    }

    static bool wt_plausible(const float *r)
    {
        const bool up = r[1] > r[0];
        for (int i = 0; i < 3; ++i)
        {
            if (r[i + 1] == r[i] || (r[i + 1] > r[i]) != up)
                return false;
        }
        return true;
    }

    // Piecewise linear, works for rising and falling raw values, clamped to 0..capacity, no extrapolation.
    [[maybe_unused]] static bool wt_liters_from_raw(float raw, float &liters)
    {
        if (!wtCal.valid)
            return false;
        const float *r = wtCal.raw;
        const bool up = r[3] > r[0];
        if (up ? raw <= r[0] : raw >= r[0])
        {
            liters = static_cast<float>(wtCal.cap);
            return true;
        }
        if (up ? raw >= r[3] : raw <= r[3])
        {
            liters = 0.0f;
            return true;
        }
        for (int i = 0; i < 3; ++i)
        {
            const float lo = r[i] < r[i + 1] ? r[i] : r[i + 1];
            const float hi = r[i] < r[i + 1] ? r[i + 1] : r[i];
            if (raw >= lo && raw <= hi)
            {
                const float t = (raw - r[i]) / (r[i + 1] - r[i]);
                const float l0 = static_cast<float>(wt_target(i, wtCal.cap));
                const float l1 = static_cast<float>(wt_target(i + 1, wtCal.cap));
                liters = l0 + (l1 - l0) * t;
                return true;
            }
        }
        return false;
    }

    [[maybe_unused]] static bool wt_percent_from_raw(float raw, float &percent)
    {
        float liters = 0.0f;
        if (!wt_liters_from_raw(raw, liters) || wtCal.cap <= 0)
            return false;
        percent = liters * 100.0f / static_cast<float>(wtCal.cap);
        if (percent < 0.0f)
            percent = 0.0f;
        if (percent > 100.0f)
            percent = 100.0f;
        return true;
    }

    static void wt_page();
    static bool real_tank_page=false;
    static uint16_t real_tank_target=4;
    static lv_obj_t *realTankStatusL=nullptr;

    static void remote_tank_command(uint16_t action)
    {
        const auto tank=tank_metadata();
        const uint32_t argument=action==1 ? static_cast<uint32_t>(wtCap)*100 : tank.id;
        const auto code=static_cast<Command>((real_tank_target==3?0x200:0x300)+action);
        if (!request_command(code,argument) && realTankStatusL && lv_obj_is_valid(realTankStatusL))
            lv_label_set_text(realTankStatusL,"HALMET: BEFEHL NICHT MÖGLICH");
    }
    static void remote_tank_begin_cb(lv_event_t *) { remote_tank_command(1); }
    static void remote_tank_page();

    static void wt_rebuild()
    {
        wtDlg = nullptr;
        wtDlgTa = nullptr;
        lv_obj_clean(settingsBody);
        wt_page();
    }

    static void wt_dlg_close()
    {
        if (wtDlg != nullptr && lv_obj_is_valid(wtDlg))
            lv_obj_delete(wtDlg);
        wtDlg = nullptr;
        wtDlgTa = nullptr;
    }

    static void wt_dlg_cancel_cb(lv_event_t *)
    {
        wt_dlg_close();
    }

    static void wt_dlg_ok_cb(lv_event_t *)
    {
        if (wtDlgTa != nullptr)
        {
            const long v = strtol(lv_textarea_get_text(wtDlgTa), nullptr, 10);
            if (v >= 1 && v <= 9999)
            {
                wtCap = static_cast<int>(v);
                wtStep = 0;
                wtMsg = nullptr;
            }
        }
        wt_dlg_close();
        wt_rebuild();
    }

    // Modal integer entry for the water tank capacity (same keyboard principle as the RPM dialog).
    static void wt_cap_cb(lv_event_t *)
    {
        wt_dlg_close();
        wtDlg = lv_obj_create(settingsBody);
        lv_obj_set_pos(wtDlg, 0, 0);
        lv_obj_set_size(wtDlg, 808, 352);
        style_panel(wtDlg);
        lv_obj_set_style_border_color(wtDlg, themed(COLOR_TEXT), LV_PART_MAIN);
        lv_obj_set_style_border_width(wtDlg, 2, LV_PART_MAIN);
        lv_obj_clear_flag(wtDlg, LV_OBJ_FLAG_SCROLLABLE);

        lv_obj_set_pos(mklabel(wtDlg, "TANKKAPAZITÄT (LITER)", &lv_font_montserrat_22, COLOR_MUTED), 16, 14);
        wtDlgTa = lv_textarea_create(wtDlg);
        lv_obj_set_pos(wtDlgTa, 16, 48);
        lv_obj_set_size(wtDlgTa, 330, 56);
        lv_textarea_set_one_line(wtDlgTa, true);
        lv_textarea_set_accepted_chars(wtDlgTa, "0123456789");
        lv_textarea_set_max_length(wtDlgTa, 4);
        lv_obj_set_style_radius(wtDlgTa, 0, LV_PART_MAIN);
        lv_obj_set_style_bg_color(wtDlgTa, themed(COLOR_BG), LV_PART_MAIN);
        lv_obj_set_style_text_color(wtDlgTa, themed(COLOR_TEXT), LV_PART_MAIN);
        lv_obj_set_style_text_font(wtDlgTa, &lv_font_montserrat_32, LV_PART_MAIN);
        lv_obj_set_style_border_color(wtDlgTa, themed(COLOR_BORDER), LV_PART_MAIN);
        char text[16];
        snprintf(text, sizeof(text), "%d", wtCap);
        lv_textarea_set_text(wtDlgTa, text);

        mkbutton(wtDlg, "OK", 380, 48, 190, 56, wt_dlg_ok_cb);
        mkbutton(wtDlg, "ABBRECHEN", 586, 48, 206, 56, wt_dlg_cancel_cb);

        lv_obj_t *kb = lv_keyboard_create(wtDlg);
        lv_keyboard_set_mode(kb, LV_KEYBOARD_MODE_NUMBER);
        lv_keyboard_set_textarea(kb, wtDlgTa);
        lv_obj_align(kb, LV_ALIGN_TOP_LEFT, 16, 118);
        lv_obj_set_size(kb, 776, 222);
        lv_obj_set_style_radius(kb, 0, LV_PART_MAIN);
        lv_obj_set_style_bg_color(kb, themed(COLOR_PANEL), LV_PART_MAIN);
        lv_obj_set_style_bg_color(kb, themed(COLOR_ACTIVE), LV_PART_ITEMS);
        lv_obj_set_style_text_color(kb, themed(COLOR_TEXT), LV_PART_ITEMS);
        lv_obj_set_style_text_font(kb, &lv_font_montserrat_28, LV_PART_ITEMS);
        lv_obj_set_style_radius(kb, 0, LV_PART_ITEMS);
        lv_obj_add_event_cb(kb, wt_dlg_ok_cb, LV_EVENT_READY, nullptr);
        lv_obj_add_event_cb(kb, wt_dlg_cancel_cb, LV_EVENT_CANCEL, nullptr);
    }

    static void wt_capture_cb(lv_event_t *)
    {
        if (!simulation_enabled()) { remote_tank_command(2); return; }
        if (wtStep > 3 || wtCap < 80)
            return;
        float raw = 0.0f;
        if (!wt_read_raw(raw))
        {
            wtMsg = "KEIN SENSORWERT";
            wtMsgOk = false;
        }
        else
        {
            wtRaw[wtStep] = raw;
            ++wtStep;
            wtMsg = nullptr;
        }
        wt_rebuild();
    }

    static void wt_repeat_cb(lv_event_t *)
    {
        if (!simulation_enabled()) { remote_tank_command(3); return; }
        if (wtStep > 0)
            --wtStep;
        wtMsg = nullptr;
        wt_rebuild();
    }

    static void wt_save_cb(lv_event_t *)
    {
        if (!simulation_enabled()) { remote_tank_command(4); return; }
        if (wtStep == 4 && wt_plausible(wtRaw))
        {
            wtCal.valid = true;
            wtCal.cap = wtCap;
            for (int i = 0; i < 4; ++i)
                wtCal.raw[i] = wtRaw[i];
            wtMsg = "ÜBERNOMMEN (NICHT PERSISTENT)";
            wtMsgOk = true;
        }
        else
        {
            wtMsg = "UNPLAUSIBEL";
            wtMsgOk = false;
        }
        wt_rebuild();
    }

    static void wt_back_cb(lv_event_t *event)
    {
        wtStep = 0;
        wtMsg = nullptr;
        wtDlg = nullptr;
        wtDlgTa = nullptr;
        service_back_cb(event);
    }

    static void wt_page()
    {
        if (!simulation_enabled()) { remote_tank_page(); return; }
        static const char *names[4] = {"VOLL", "- 40 l", "- 80 l", "LEER"};
        static const char *captureText[4] = {"VOLL", "ENTNOMMEN", "ENTNOMMEN", "LEER"};
        static const char *instruction[4] = {
            "Fülle den Wassertank vollständig. Bestätige anschließend VOLL.",
            "Entnimm exakt 40 Liter. Bestätige anschließend.",
            "Entnimm weitere exakt 40 Liter. Bestätige anschließend.",
            "Leere den Wassertank vollständig. Bestätige anschließend LEER."};
        char text[96];
        const bool capOk = wtCap >= 80;
        const bool plausible = wtStep == 4 && wt_plausible(wtRaw);

        lv_obj_set_pos(mklabel(settingsBody, "WASSERTANK", &lv_font_montserrat_22, COLOR_MUTED), 24, 6);
        snprintf(text, sizeof(text), "Tankkapazität: %d l", wtCap);
        mkbutton(settingsBody, text, 24, 36, 380, 54, wt_cap_cb);

        for (int i = 0; i < 4; ++i)
        {
            const char *mark = wtStep == i ? "> " : "   ";
            if (i < wtStep)
                snprintf(text, sizeof(text), "%s%d  %s   %d l   Rohwert %.2f", mark, i + 1, names[i],
                         wt_target(i, wtCap), wtRaw[i]);
            else
                snprintf(text, sizeof(text), "%s%d  %s   %d l   ---", mark, i + 1, names[i],
                         wt_target(i, wtCap));
            lv_obj_set_pos(mklabel(settingsBody, text, &lv_font_montserrat_22,
                                   i <= wtStep ? COLOR_TEXT : COLOR_MUTED),
                           24, 100 + i * 30);
        }

        lv_obj_t *info;
        if (!capOk)
        {
            info = mklabel(settingsBody, "KAPAZITÄT MINDESTENS 80 L", &lv_font_montserrat_22);
            lv_obj_set_style_text_color(info, lv_color_hex(0xFF5252), LV_PART_MAIN);
        }
        else if (wtStep < 4)
            info = mklabel(settingsBody, instruction[wtStep], &lv_font_montserrat_22);
        else if (plausible)
            info = mklabel(settingsBody, "Plausibilität: OK - bereit zum Speichern", &lv_font_montserrat_22);
        else
        {
            info = mklabel(settingsBody, "Plausibilität: FEHLER - Rohwerte nicht streng monoton",
                           &lv_font_montserrat_22);
            lv_obj_set_style_text_color(info, lv_color_hex(0xFF5252), LV_PART_MAIN);
        }
        lv_obj_set_pos(info, 24, 228);

        if (wtMsg != nullptr)
        {
            lv_obj_t *status = mklabel(settingsBody, wtMsg, &lv_font_montserrat_22);
            lv_obj_set_style_text_color(status, lv_color_hex(wtMsgOk ? 0x4CAF50 : 0xFF5252), LV_PART_MAIN);
            lv_obj_set_pos(status, 24, 262);
        }

        if (capOk && wtStep < 4)
            mkbutton(settingsBody, captureText[wtStep], 24, 300, 300, 54, wt_capture_cb);
        else if (capOk && plausible)
            mkbutton(settingsBody, "KALIBRIERUNG SPEICHERN", 24, 300, 300, 54, wt_save_cb);
        if (wtStep > 0)
            mkbutton(settingsBody, "PUNKT WIEDERHOLEN", 340, 300, 220, 54, wt_repeat_cb);
        mkbutton(settingsBody, wtStep > 0 ? "ABBRECHEN" : "ZURÜCK", 576, 300, 220, 54, wt_back_cb);
    }

    static void wt_open()
    {
        calibration_page=real_tank_target==3?0:1;
        real_tank_page=!simulation_enabled();
        set_calibration_pages(true,false);
        wtStep = 0;
        wtMsg = nullptr;
        wtDlg = nullptr;
        wtDlgTa = nullptr;
        wt_page();
    }

    static void remote_tank_page()
    {
        const auto t=tank_metadata();
        const bool staging=t.valid&&t.target==real_tank_target&&t.id&&t.state!=0&&t.state!=4&&t.state!=6;
        const auto result=command_status();
        const bool pending=result.state==CommandState::Preparing||result.state==CommandState::Pending||
            result.state==CommandState::ReadingBack||result.state==CommandState::UnknownOutcome;
        const char *names[4]={"VOLL","C-40","C-80","LEER"};
        const char *instructions[4]={"Tank vollständig füllen. Anschließend VOLL bestätigen.",
            "Exakt 40 Liter entnehmen. Anschließend bestätigen.",
            "Weitere exakt 40 Liter entnehmen. Anschließend bestätigen.",
            "Tank vollständig leeren. Anschließend LEER bestätigen."};
        char text[128];
        lv_obj_set_pos(mklabel(settingsBody,real_tank_target==3?"DIESELTANK":"WASSERTANK",
                              &lv_font_montserrat_22,COLOR_MUTED),24,6);
        snprintf(text,sizeof(text),"Tankkapazität: %.0f l",staging?t.capacity:float(wtCap));
        auto cap=mkbutton(settingsBody,text,24,36,380,54,wt_cap_cb);
        if(staging||pending)lv_obj_add_state(cap,LV_STATE_DISABLED);
        for(int i=0;i<4;++i)
        {
            const bool captured=staging&&(t.mask&(1<<i));
            float liters=i==3?0:(staging?t.capacity:wtCap)-40*i;
            if(captured)snprintf(text,sizeof(text),"%s%d  %s   %.0f l   Rohwert %.3f %s",
                t.next==i?"> ":"  ",i+1,names[i],liters,t.points[i],t.unit==1?"Ohm":"V");
            else snprintf(text,sizeof(text),"%s%d  %s   %.0f l   ---",staging&&t.next==i?"> ":"  ",i+1,names[i],liters);
            lv_obj_set_pos(mklabel(settingsBody,text,&lv_font_montserrat_22,captured?COLOR_TEXT:COLOR_MUTED),
                           24,100+i*30);
        }
        const char *instruction=!staging?"HALMET-Assistent starten (Kapazität > 80 l).":
            t.state==2?"HALMET: bereit zum Speichern":t.state==5?"HALMET: Fehler - letzten Punkt wiederholen":
            t.next<4?instructions[t.next]:"HALMET: vier Punkte aufgenommen";
        lv_obj_set_pos(mklabel(settingsBody,instruction,&lv_font_montserrat_22),24,228);
        realTankStatusL=mklabel(settingsBody,remote_command_text(),&lv_font_montserrat_18);
        lv_obj_set_pos(realTankStatusL,24,262);
        lv_obj_t *action=nullptr;
        if(!staging)action=mkbutton(settingsBody,"BEGIN",24,300,300,54,remote_tank_begin_cb);
        else if(t.state==2||t.state==5&&t.mask==15)action=mkbutton(settingsBody,"KALIBRIERUNG SPEICHERN",24,300,300,54,wt_save_cb);
        else if(t.state==1&&t.next<4)action=mkbutton(settingsBody,t.next==0?"VOLL":t.next==3?"LEER":"ENTNOMMEN",24,300,300,54,wt_capture_cb);
        if(action&&(pending||(!staging&&wtCap<=80)))lv_obj_add_state(action,LV_STATE_DISABLED);
        if(staging&&t.mask)
        {
            auto repeat=mkbutton(settingsBody,"PUNKT WIEDERHOLEN",340,300,220,54,wt_repeat_cb);
            if(pending)lv_obj_add_state(repeat,LV_STATE_DISABLED);
        }
        mkbutton(settingsBody,staging?"ABBRECHEN":"ZURÜCK",576,300,220,54,wt_back_cb);
    }
    static void calibration_refresh()
    {
        if(simulation_enabled()||calibration_page<0)return;
        const auto status=command_status();
        if(calibration_page==2 && rpmStatusL && lv_obj_is_valid(rpmStatusL))
            lv_label_set_text(rpmStatusL,remote_command_text());
        if(calibration_page==3 && motorStatusL && lv_obj_is_valid(motorStatusL))
        {
            lv_label_set_text(motorStatusL,remote_command_text());
            if(status.code==Command::Hours&&status.state==CommandState::Success)motorDirty=false;
            motor_refresh();
        }
        if(calibration_page<=1&&real_tank_page)
        {
            const auto t=tank_metadata();
            if (realTankStatusL && lv_obj_is_valid(realTankStatusL))
            {
                char live[128];
                float raw;
                if (t.valid && t.raw.try_get(raw))
                    snprintf(live,sizeof(live),"%s  RAW %.3f %s",remote_command_text(),raw,
                             t.unit==1?"Ohm":"V");
                else
                    snprintf(live,sizeof(live),"%s  RAW -- (%s)",remote_command_text(),
                             t.valid?environment_quality_text(t.raw.metadata().validity):"veraltet / unbekannt");
                lv_label_set_text(realTankStatusL,live);
            }
            static uint32_t last_id=UINT32_MAX,last_rev=UINT32_MAX;
            static uint16_t last_mask=UINT16_MAX,last_state=UINT16_MAX,last_next=UINT16_MAX;
            static bool last_valid=false;
            static CommandState last_command=CommandState::Unavailable;
            if(t.id!=last_id||t.revision!=last_rev||t.mask!=last_mask||t.state!=last_state||
               t.next!=last_next||t.valid!=last_valid||status.state!=last_command)
            {
                last_id=t.id;last_rev=t.revision;last_mask=t.mask;last_state=t.state;last_next=t.next;
                last_valid=t.valid;last_command=status.state;
                if(!wtDlg||!lv_obj_is_valid(wtDlg))wt_rebuild();
            }
        }
    }
    static void calibration_clear_widgets()
    {
        motorValueL=nullptr;motorStatusL=nullptr;
        for(auto &label:rpmInfoL)label=nullptr;
        rpmStatusL=nullptr;rpmDlg=nullptr;rpmDlgTa=nullptr;
        wtDlg=nullptr;wtDlgTa=nullptr;realTankStatusL=nullptr;
        real_tank_page=false;
    }

    static void service_open_cb(lv_event_t *event)
    {
        static const char *titles[4] = {"DIESELTANK", "WASSERTANK", "DREHZAHL", "MOTORSTUNDEN"};
        const int i = static_cast<int>(reinterpret_cast<intptr_t>(lv_event_get_user_data(event)));
        calibration_leave();
        lv_obj_clean(settingsBody);
        if (i == 3)
        {
            motor_page();
            return;
        }
        if (i == 2)
        {
            rpm_open();
            return;
        }
        if (i == 1 || (!simulation_enabled() && i == 0))
        {
            real_tank_target=i==0?3:4;
            wt_open();
            return;
        }
        lv_obj_set_pos(mklabel(settingsBody, titles[i], &lv_font_montserrat_22, COLOR_MUTED), 24, 10);
        lv_obj_set_pos(mklabel(settingsBody, "Funktion noch nicht implementiert", &lv_font_montserrat_22), 24, 70);
        mkbutton(settingsBody, "ZURÜCK", 24, 300, 240, 54, service_back_cb);
    }

    static void build_ship_tab()
    {
        lv_obj_set_pos(mklabel(settingsBody, "KALIBRIERUNG", &lv_font_montserrat_22, COLOR_MUTED), 24, 10);
        static const char *names[4] = {"DIESELTANK", "WASSERTANK", "DREHZAHL", "MOTORSTUNDEN"};
        for (int i = 0; i < 4; ++i)
            mkbutton(settingsBody, names[i], 24 + (i % 2) * 404, 56 + (i / 2) * 104, 380, 80, service_open_cb, i);
    }    static void settings_tab(lv_event_t *event)    {
        calibration_leave();
        diagnosticsL=nullptr;
        firmwareDiagnosticsL=nullptr;
        int selected = static_cast<int>(reinterpret_cast<intptr_t>(lv_event_get_user_data(event)));
        update_settings_tab_selection(selected);
        const char *content[] = {
            nullptr,
            nullptr,
            "HALMET: OFFLINE\nNMEA 2000: OFFLINE\nGPS: NICHT VERFÜGBAR"};
        lv_obj_clean(settingsBody);
        for (int i = 0; i < 3; ++i)
            backlightModeButtons[i] = nullptr;
        themeButtons[0] = nullptr;
        themeButtons[1] = nullptr;
        themeButtons[2] = nullptr;
        if (selected == 0)
        {
            build_display_tab();
            return;
        }
        if (selected == 1)
        {
            build_ship_tab();
            return;
        }
        lv_obj_t *txt = mklabel(settingsBody, content[selected], &lv_font_montserrat_22);
        diagnosticsL=txt;
        lv_obj_set_style_text_line_space(txt, 12, LV_PART_MAIN);
        lv_obj_set_pos(txt, 24, 24);
        firmwareDiagnosticsL=mklabel(settingsBody, "", &lv_font_montserrat_18);
        lv_obj_set_style_text_line_space(firmwareDiagnosticsL, 2, LV_PART_MAIN);
        lv_obj_set_pos(firmwareDiagnosticsL, 24, 140);
        diagnostics_refresh();
    }

    static void show_settings()
    {
        clear_page(false);
        page_title("EINSTELLUNGEN");
        settingsTabs[0] = mkbutton(mainc, "DISPLAY", 24, 64, 190, 54, settings_tab, 0);
        settingsTabs[1] = mkbutton(mainc, "SCHIFF", 226, 64, 190, 54, settings_tab, 1);
        settingsTabs[2] = mkbutton(mainc, "DIAGNOSE", 428, 64, 190, 54, settings_tab, 2);
        update_settings_tab_selection(0);
        settingsBody = lv_obj_create(mainc);
        lv_obj_set_pos(settingsBody, 24, 138);
        lv_obj_set_size(settingsBody, 832, 380);
        style_panel(settingsBody);
        for (int i = 0; i < 3; ++i)
            backlightModeButtons[i] = nullptr;
        themeButtons[0] = nullptr;
        themeButtons[1] = nullptr;
        themeButtons[2] = nullptr;
        build_display_tab();
    }

    static void update_nav_selection()
    {
        for (int i = 0; i < NAV_ITEMS; ++i)
        {
            lv_obj_set_style_bg_color(navButtons[i],
                                      themed(i == current_page ? COLOR_ACTIVE : COLOR_PANEL),
                                      LV_PART_MAIN);
        }
    }

    static void show_page(int page)
    {
        current_page = page;
        switch (page)
        {
        case PAGE_HOME:
            show_home();
            break;
        case PAGE_MOTOR:
            show_motor();
            break;
        case PAGE_TANKS:
            show_tanks();
            break;
        case PAGE_WEATHER:
            show_weather();
            break;
        case PAGE_GRAPHS:
            show_graphs();
            break;
        case PAGE_ALARMS:
            show_alarms();
            break;
        case PAGE_SETUP:
            show_settings();
            break;
        default:
            show_settings();
            break;
        }
        update_nav_selection();
    }

    static void nav_click(lv_event_t *event)
    {
        int page = static_cast<int>(reinterpret_cast<intptr_t>(lv_event_get_user_data(event)));
        show_page(page);
    }

    static void make_top()
    {
        lv_obj_t *top = lv_obj_create(screen);
        lv_obj_set_pos(top, 0, 0);
        lv_obj_set_size(top, W, TOP);
        style_panel(top, COLOR_TOP);

        lv_obj_t *burger = mkbutton(top, LV_SYMBOL_LIST, 0, 0, NAV, TOP, toggle_menu);
        lv_obj_set_style_border_width(burger, 0, LV_PART_MAIN);
        lv_obj_set_style_bg_color(burger, lv_color_hex(COLOR_TOP), LV_PART_MAIN);

        gpsStatusIcon = mklabel(top, LV_SYMBOL_GPS, &lv_font_montserrat_22, COLOR_MUTED);
        lv_obj_set_pos(gpsStatusIcon, 168, 16);
        n2kStatusL = mklabel(top, "N2K", &lv_font_montserrat_18, COLOR_MUTED);
        lv_obj_set_pos(n2kStatusL, 222, 19);
        testDataL = mklabel(top, "TESTDATEN", &lv_font_montserrat_18, COLOR_TEST_DATA);
        lv_obj_set_pos(testDataL, 330, 19);
        if (!simulation_enabled())
            lv_obj_add_flag(testDataL, LV_OBJ_FLAG_HIDDEN);

        halmetStatusRing = lv_obj_create(top);
        lv_obj_set_pos(halmetStatusRing, 280, 16);
        lv_obj_set_size(halmetStatusRing, 24, 24);
        lv_obj_set_style_radius(halmetStatusRing, LV_RADIUS_CIRCLE, LV_PART_MAIN);
        lv_obj_set_style_bg_opa(halmetStatusRing, LV_OPA_TRANSP, LV_PART_MAIN);
        lv_obj_set_style_border_width(halmetStatusRing, 2, LV_PART_MAIN);
        lv_obj_clear_flag(halmetStatusRing, LV_OBJ_FLAG_SCROLLABLE);

        static const lv_point_precise_t halmet_mark_points[4][3] = {
            {{292, 21}, {292, 26}, {292, 26}},
            {{286, 28}, {292, 34}, {298, 28}},
            {{286, 28}, {298, 28}, {298, 28}},
            {{292, 26}, {292, 28}, {292, 28}},
        };
        static const uint32_t halmet_mark_point_counts[4] = {2, 3, 2, 2};
        for (int i = 0; i < 4; ++i)
        {
            halmetStatusLines[i] = lv_line_create(top);
            lv_line_set_points(halmetStatusLines[i], halmet_mark_points[i], halmet_mark_point_counts[i]);
            lv_obj_set_style_line_width(halmetStatusLines[i], 2, LV_PART_MAIN);
            lv_obj_set_style_line_opa(halmetStatusLines[i], LV_OPA_COVER, LV_PART_MAIN);
        }

        dateL = mklabel(top, "--.--.--", &lv_font_montserrat_18, COLOR_MUTED);
        lv_obj_set_pos(dateL, 650, 19);
        utcTimeL = mklabel(top, "UTC --:--", &lv_font_montserrat_18, COLOR_MUTED);
        lv_obj_set_pos(utcTimeL, 742, 19);
        localTimePrefixL = mklabel(top, "Local Time", &lv_font_montserrat_18, COLOR_MUTED);
        lv_obj_set_pos(localTimePrefixL, 846, 19);
        localTimeL = mklabel(top, "--:--", &lv_font_montserrat_18, COLOR_MUTED);
        lv_obj_align(localTimeL, LV_ALIGN_RIGHT_MID, -18, 0);

        update_status_indicators();
        update_time_display();
    }

    static void make_menu()
    {
        menu = lv_obj_create(screen);
        lv_obj_set_pos(menu, 0, TOP);
        lv_obj_set_size(menu, NAV, CONTENT_H);
        style_panel(menu);

        const char *names[NAV_ITEMS] = {
            "HOME", "MOTOR", "TANKS", "UMGEBUNG", "GRAPHEN", "ALARME", "SETUP"};
        const int pages[NAV_ITEMS] = {
            PAGE_HOME, PAGE_MOTOR, PAGE_TANKS, PAGE_WEATHER,
            PAGE_GRAPHS, PAGE_ALARMS, PAGE_SETUP};
        for (int i = 0; i < NAV_ITEMS; ++i)
        {
            const int y = i * CONTENT_H / NAV_ITEMS;
            const int next_y = (i + 1) * CONTENT_H / NAV_ITEMS;
            navButtons[i] = mkbutton(menu, names[i], 0, y, NAV, next_y - y,
                                     nav_click, static_cast<intptr_t>(pages[i]));
        }
    }

    static void make_content()
    {
        mainc = lv_obj_create(screen);
        lv_obj_set_pos(mainc, CONTENT_X, CONTENT_Y);
        lv_obj_set_size(mainc, CONTENT_W, CONTENT_H);
        style_panel(mainc, COLOR_BG);
        lv_obj_add_event_cb(mainc, mainc_size_cb, LV_EVENT_SIZE_CHANGED, nullptr);

        rightc = lv_obj_create(screen);
        lv_obj_set_pos(rightc, RIGHT_X, CONTENT_Y);
        lv_obj_set_size(rightc, RIGHT_W, CONTENT_H);
        style_panel(rightc);

        const char *names[] = {"SOG", "TIEFE", "TWS", "TWD"};
        const char *values[] = {"--.- kn", "--.- m", "--.- kn", "---°"};
        for (int i = 0; i < 4; ++i)
        {
            lv_obj_t *box = lv_obj_create(rightc);
            if (i == 1)
                depthTile = box;
            lv_obj_set_pos(box, 0, i * 136);
            lv_obj_set_size(box, RIGHT_W, 136);
            style_panel(box);
            lv_obj_t *name = mklabel(box, names[i], &lv_font_montserrat_18, COLOR_MUTED);
            lv_obj_set_pos(name, 12, 10);
            if (i == 1)
                depthNameL = name;
            rightValueL[i] = mklabel(box, values[i], &lv_font_montserrat_32);
            lv_obj_align(rightValueL[i], LV_ALIGN_CENTER, 0, 12);
            if (i == 2 || i == 3)
            {
                lv_obj_align(rightValueL[i], LV_ALIGN_CENTER, 0, -12);
                rightValueSubL[i] = mklabel(box, i == 2 ? "-- Bft" : "---",
                                            &lv_font_montserrat_18, COLOR_MUTED);
                lv_obj_align(rightValueSubL[i], LV_ALIGN_CENTER, 0, 32);
            }
        }

        drawerToggle = mkbutton(screen, LV_SYMBOL_RIGHT,
                                W - DRAWER_HANDLE_W,
                                CONTENT_Y + (CONTENT_H - 88) / 2,
                                DRAWER_HANDLE_W, 88,
                                toggle_drawer);
        drawerToggleLabel = lv_obj_get_child(drawerToggle, 0);
        lv_obj_align(drawerToggleLabel, LV_ALIGN_CENTER, 0, 16);
        update_drawer_control();

        for (int i = 0; i < 3; ++i)
        {
            lv_obj_t *grip = lv_obj_create(drawerToggle);
            lv_obj_set_pos(grip, 11, 14 + i * 8);
            lv_obj_set_size(grip, 14, 2);
            lv_obj_set_style_bg_color(grip, lv_color_hex(COLOR_MUTED), LV_PART_MAIN);
            lv_obj_set_style_bg_opa(grip, LV_OPA_COVER, LV_PART_MAIN);
            lv_obj_set_style_border_width(grip, 0, LV_PART_MAIN);
            square(grip);
            lv_obj_clear_flag(grip, LV_OBJ_FLAG_SCROLLABLE);
        }
    }

    static void ack(lv_event_t *)
    {
        if (!simulation_enabled() && !m.alarm_ack_enabled) return;
        Serial.println("ALARM ACK BUTTON");
        const AlarmAckRequestResult result = request_alarm_acknowledgement(m.active);
        if (result == AlarmAckRequestResult::TransportUnavailable)
            Serial.println("ALARM ACK TRANSPORT unavailable");
    }

    static const char *alarm_text(int i)
    {
        static const char *text[] = {
            "FEUER IM MOTORRAUM!",
            "MOTORÖLDRUCK ZU NIEDRIG!",
            "ABGAS ZU HEISS!",
            "MOTOR ZU HEISS!",
            "WASSER IN DER BILGE!"};
        return text[i];
    }

    static uint32_t alarm_color(int i)
    {
        return i == 4 ? 0x087CC4 : (i == 1 ? 0xE69F00 : 0xC62828);
    }

    static void alarm_refresh()
    {
        const bool valid = m.alarm_status_valid;
        const uint8_t active = valid || m.real_alarm_cached ? m.active : 0;
        const uint8_t unacknowledged = active & static_cast<uint8_t>(~m.muted);
        backlight_alarm(unacknowledged != 0);

        // Rebuild overlay and active list only on state change so touches are not destroyed every second.
        static bool known = false;
        static bool last_valid = false;
        static bool last_ack_enabled = false;
        static uint8_t last_active = 0, last_muted = 0;
        if (known && valid == last_valid && active == last_active && m.muted == last_muted &&
            m.alarm_ack_enabled == last_ack_enabled)
            return;
        known = true;
        last_valid = valid;
        last_ack_enabled = m.alarm_ack_enabled;
        last_active = active;
        last_muted = m.muted;

        if (alarmBody != nullptr && alarmTabSelected == 0)
            alarm_active_fill();

        if (!active)
        {
            lv_obj_add_flag(alarmc, LV_OBJ_FLAG_HIDDEN);
            return;
        }

        int front = 0;
        while (front < 5 && !(active & (1 << front)))
            ++front;
        int more = 0;
        for (int i = front + 1; i < 5; ++i)
            if (active & (1 << i))
                ++more;

        lv_obj_clear_flag(alarmc, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clean(alarmc);
        lv_obj_set_style_bg_color(alarmc, lv_color_hex(alarm_color(front)), LV_PART_MAIN);
        theme_locked_day = true;
        lv_obj_t *txt = mklabel(alarmc, alarm_text(front), &lv_font_montserrat_48);
        lv_obj_set_style_text_align(txt, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
        lv_obj_center(txt);
        if (more > 0)
        {
            char more_text[32];
            if (active == ((1U << static_cast<uint8_t>(Alarm::Fire)) | (1U << static_cast<uint8_t>(Alarm::Bilge))))
                snprintf(more_text, sizeof(more_text), "+ BILGE");
            else
                snprintf(more_text, sizeof(more_text), more == 1 ? "+1 WEITERER ALARM" : "+%d WEITERE ALARME", more);
            lv_obj_t *extra = mklabel(alarmc, more_text, &lv_font_montserrat_32);
            lv_obj_align(extra, LV_ALIGN_CENTER, 0, 80);
        }
        auto button=mkbutton(alarmc, valid?"HORN QUITTIEREN":"VERALTET - QUITTIERUNG GESPERRT", 260, 420, 504, 100, ack);
        if (!simulation_enabled() && !m.alarm_ack_enabled) lv_obj_add_state(button,LV_STATE_DISABLED);
        theme_locked_day = false;
    }

    void ui_init()
    {
        init_fonts();
        screen = lv_screen_active();
        lv_obj_set_style_bg_color(screen, lv_color_hex(COLOR_BG), LV_PART_MAIN);
        lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, LV_PART_MAIN);
        lv_obj_clear_flag(screen, LV_OBJ_FLAG_SCROLLABLE);

        make_top();
        make_menu();
        make_content();

        alarmc = lv_obj_create(screen);
        lv_obj_set_pos(alarmc, 0, 0);
        lv_obj_set_size(alarmc, W, H);
        style_panel(alarmc, 0xC62828);
        lv_obj_add_flag(alarmc, LV_OBJ_FLAG_HIDDEN);

        show_page(PAGE_HOME);
        set_menu_visible(false);
    }

    void ui_set_model(const Model &value)
    {
        m = value;
        if (simulation_enabled())
        {
            rpm_load();
            rpmRaw = m.rpm;
            m.rpm = rpmRaw * rpmFactor;
        }
        motor_update();
        rpm_refresh();
        calibration_refresh();
        update_status_indicators();
        update_time_display();
        update_page_values();
        diagnostics_refresh();
        graph_refresh();
        weather_refresh();

        alarm_refresh();
        environment_refresh();
    }

    void ui_tick()
    {
        backlight_tick([]() {
            show_page(PAGE_HOME);
            set_menu_visible(false);
        });
        update_home_gps();
        update_auto_theme();
    }
}
