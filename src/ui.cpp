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
    static constexpr float RPM_MAX = 3000.0f;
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
    static lv_obj_t *graphTabs[4] = {nullptr, nullptr, nullptr, nullptr};
    static lv_obj_t *alarmBody = nullptr;
    static lv_obj_t *settingsBody = nullptr;
    static lv_obj_t *navButtons[NAV_ITEMS] = {
        nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr};
    static bool menu_open = true;
    static bool right_open = true;
    static int current_page = PAGE_HOME;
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

        const bool local_valid = m.position_valid && m.local_time_valid;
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
        latL = nullptr;
        lonL = nullptr;
        motorRpmHoursL = nullptr;
        motorHoursL = nullptr;
        motorScale = nullptr;
        motorNeedle = nullptr;
        reset_tank(motorTank);
        reset_tank(waterTank);
        reset_tank(tanksDiesel);
        wxv = WxView{};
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
        for (int i = 0; i < 4; ++i)
            graphTabs[i] = nullptr;
        alarmBody = nullptr;
        settingsBody = nullptr;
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
        t.liters = mklabel(mainc, "-- l / 150 l", &lv_font_montserrat_24);
        lv_obj_set_width(t.liters, 200);
        lv_obj_set_style_text_align(t.liters, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
        lv_obj_set_pos(t.liters, cx - 100, top + 36 + h + 2 * TANK_BORDER + 12);
    }

    static void update_tank(TankView &t, float pct, bool water, lv_color_t value_color)
    {
        if (t.pct == nullptr)
            return;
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
        snprintf(text, sizeof(text), "%.0f l / %d l", floorf(pct * TANK_CAPACITY_L / 100.0f + 0.5f),
                 TANK_CAPACITY_L);
        lv_label_set_text(t.liters, text);
        lv_obj_set_style_text_color(t.liters, value_color, LV_PART_MAIN);
    }

    static void update_page_values()
    {
        const lv_color_t value_color = themed(m.synthetic_data ? COLOR_TEST_DATA : COLOR_TEXT);
        const lv_color_t muted_color = themed(COLOR_MUTED);
        if (latL != nullptr && lonL != nullptr && (m.n2k || m.synthetic_data))
        {
            lv_label_set_text(latL, m.lat);
            lv_label_set_text(lonL, m.lon);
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
                snprintf(value_text, sizeof(value_text), "%.1f kn", m.sog);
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
            snprintf(value_text, sizeof(value_text), "%.0f", m.rpm);
            lv_label_set_text(motorRpmHoursL, value_text);
            lv_obj_set_style_text_color(motorRpmHoursL, value_color, LV_PART_MAIN);
        }
        if (motorHoursL != nullptr)
        {
            snprintf(value_text, sizeof(value_text), "%.1f h", motor_hours_value());
            lv_label_set_text(motorHoursL, value_text);
            lv_obj_set_style_text_color(motorHoursL, value_color, LV_PART_MAIN);
        }
        if (motorScale != nullptr && motorNeedle != nullptr)
        {
            float rpm = m.rpm;
            if (!(rpm > 0.0f))
                rpm = 0.0f;
            if (rpm > RPM_MAX)
                rpm = RPM_MAX;
            lv_scale_set_line_needle_value(motorScale, motorNeedle, 170, static_cast<int32_t>(rpm));
            lv_obj_set_style_line_color(motorNeedle, value_color, LV_PART_MAIN);
        }
        update_tank(motorTank, m.synthetic_data ? tank_test_level(17000) : m.diesel_percent, false, value_color);
        update_tank(waterTank, m.synthetic_data ? tank_test_level(0) : m.fresh_percent, true, value_color);
        update_tank(tanksDiesel, m.synthetic_data ? tank_test_level(17000) : m.diesel_percent, false,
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
        lv_obj_t *hint = mklabel(mainc,
                                "GPS-Anzeige wird alle 30 Sekunden aktualisiert",
                                &lv_font_montserrat_18, COLOR_MUTED);
        lv_obj_set_pos(hint, 24, 490);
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
        lv_scale_set_total_tick_count(motorScale, 31);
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
        for (int v = 0; v <= 3000; v += 500)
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
        const lv_color_t val_color = themed(m.synthetic_data ? COLOR_TEST_DATA : COLOR_TEXT);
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
        if (m.synthetic_data)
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

    static void show_weather()
    {
        clear_page(false);
        page_title("WETTER");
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
        for (int i = 0; i < 4; ++i)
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
        static const char *names[4] = {"BAROMETER", "TWS", "TWA", "AUSSENTEMP."};
        static const char *units[4] = {"hPa", "kn", "\xC2\xB0", "\xC2\xB0""C"};
        const int s = graphSel;
        const lv_color_t value_color = themed(m.synthetic_data ? COLOR_TEST_DATA : COLOR_TEXT);

        lv_obj_set_style_bg_color(graphChart, themed(COLOR_BG), LV_PART_MAIN);
        lv_obj_set_style_border_color(graphChart, themed(COLOR_BORDER), LV_PART_MAIN);
        lv_obj_set_style_line_color(graphChart, themed(COLOR_BORDER), LV_PART_MAIN);
        lv_chart_set_series_color(graphChart, graphSeries, s == 1 ? themed(COLOR_TWS) : value_color);

        // Snapshot taken under the history lock; scaling, reduction and drawing happen outside it.
        static const uint16_t period_min[4] = {60, 180, 720, 1440};
        static const MeteoField fields[4] = {MeteoField::Pressure, MeteoField::Tws, MeteoField::Twa,
                                              MeteoField::Temperature};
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
                ymin = s == 1 ? 0 : static_cast<int>(floorf(l / step)) * step;
                ymax = static_cast<int>(ceilf(h / step)) * step;
                if (ymax == ymin)
                    ymax = ymin + step;
                if (s == 3 && ymax - ymin < 2 * step)
                    ymax = ymin + 2 * step;
                const int n = (ymax - ymin) / step;
                if (n <= 5 || (s == 1 && n <= 6) || (step >= 10 && n <= 7))
                    break;
            }
            // A single interval would leave only top and bottom lines: add labelled intermediate lines.
            grid = (ymax - ymin) == step && s != 3 ? step / 5 : step;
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
            if (!meteo_history_gust_pending(g))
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

        static const char *ytitles[4] = {"DRUCK [hPa]", "TWS [kn]", "TWA [\xC2\xB0]", "AUSSENTEMP. [\xC2\xB0""C]"};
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

    static void alarm_tab(lv_event_t *event)
    {
        int selected = static_cast<int>(reinterpret_cast<intptr_t>(lv_event_get_user_data(event)));
        lv_obj_clean(alarmBody);
        lv_obj_t *txt = mklabel(alarmBody,
                               selected == 0 ? "KEINE AKTIVEN ALARME" : "ALARMEINTRÄGE: --",
                               &lv_font_montserrat_24,
                               selected == 0 ? COLOR_TEXT : COLOR_MUTED);
        lv_obj_center(txt);
    }

    static void show_alarms()
    {
        clear_page(false);
        page_title("ALARME");
        mkbutton(mainc, "AKTIVE ALARME", 24, 64, 250, 54, alarm_tab, 0);
        mkbutton(mainc, "HISTORIE", 286, 64, 190, 54, alarm_tab, 1);
        alarmBody = lv_obj_create(mainc);
        lv_obj_set_pos(alarmBody, 24, 138);
        lv_obj_set_size(alarmBody, 832, 380);
        style_panel(alarmBody);
        lv_obj_t *txt = mklabel(alarmBody, "KEINE AKTIVEN ALARME", &lv_font_montserrat_24);
        lv_obj_center(txt);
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

    static lv_obj_t *themeButtons[2] = {nullptr, nullptr};

    static void update_theme_selection()
    {
        for (int i = 0; i < 2; ++i)
        {
            if (themeButtons[i] != nullptr)
                lv_obj_set_style_bg_color(themeButtons[i],
                                          themed((i == 1) == night_theme ? COLOR_ACTIVE : COLOR_PANEL),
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

    static void theme_select_cb(lv_event_t *event)
    {
        const int selected = static_cast<int>(reinterpret_cast<intptr_t>(lv_event_get_user_data(event)));
        apply_theme(selected == 1);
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
        mkbutton(settingsBody, "AUTO", 366, 244, 154, 54, nullptr);
        update_theme_selection();
        update_backlight_mode_selection();
    }

    static void build_ship_tab();

    // Navigation placeholders only: no calibration, values, storage or HALMET communication.
    static void service_back_cb(lv_event_t *)
    {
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
        return motorHours;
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
        snprintf(text, sizeof(text), "%.1f h", motorDirty ? static_cast<double>(motorEdit) : motorHours);
        lv_label_set_text(motorValueL, text);
    }

    // Counts real elapsed time while RPM > 0; invalid RPM arrives as 0 and does not count.
    static void motor_update()
    {
        motor_load();
        const uint32_t now = millis();
        const bool running = m.rpm > 0.0f;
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
            motorEdit = static_cast<float>(motorHours);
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
        rpm_load();
        rpmMode = 0;
        rpmEditFactor = rpmFactor;
        rpmEditRef = static_cast<float>(static_cast<int>(rpmRaw * rpmFactor + 0.5f));
        rpmDlg = nullptr;
        rpmDlgTa = nullptr;
        rpm_page();
    }
    static void service_open_cb(lv_event_t *event)
    {
        static const char *titles[4] = {"DIESELTANK", "WASSERTANK", "DREHZAHL", "MOTORSTUNDEN"};
        const int i = static_cast<int>(reinterpret_cast<intptr_t>(lv_event_get_user_data(event)));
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
        int selected = static_cast<int>(reinterpret_cast<intptr_t>(lv_event_get_user_data(event)));
        update_settings_tab_selection(selected);
        const char *content[] = {
            nullptr,
            nullptr,
            "HALMET: OFFLINE\nNMEA 2000: OFFLINE\nGPS: NICHT VERFÜGBAR\nVERSIONEN / FEHLERZÄHLER"};
        lv_obj_clean(settingsBody);
        for (int i = 0; i < 3; ++i)
            backlightModeButtons[i] = nullptr;
        themeButtons[0] = nullptr;
        themeButtons[1] = nullptr;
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
        lv_obj_set_style_text_line_space(txt, 12, LV_PART_MAIN);
        lv_obj_set_pos(txt, 24, 24);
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
        localTimeL = mklabel(top, "--:--", &lv_font_montserrat_24, COLOR_MUTED);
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
            "HOME", "MOTOR", "TANKS", "WETTER", "GRAPHEN", "ALARME", "SETUP"};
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
        // HALMET validates and acknowledges active alarm channels.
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
        if (!m.active)
        {
            lv_obj_add_flag(alarmc, LV_OBJ_FLAG_HIDDEN);
            backlight_alarm(false);
            return;
        }

        int front = 0;
        while (front < 5 && !(m.active & (1 << front)))
            ++front;

        lv_obj_clear_flag(alarmc, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clean(alarmc);
        lv_obj_set_style_bg_color(alarmc, lv_color_hex(alarm_color(front)), LV_PART_MAIN);
        theme_locked_day = true;
        lv_obj_t *txt = mklabel(alarmc, alarm_text(front), &lv_font_montserrat_48);
        lv_obj_set_style_text_align(txt, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
        lv_obj_center(txt);
        mkbutton(alarmc, "HORN QUITTIEREN", 260, 420, 504, 100, ack);
        theme_locked_day = false;
        backlight_alarm(true);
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
        rpm_load();
        rpmRaw = m.rpm;
        m.rpm = rpmRaw * rpmFactor;
        motor_update();
        rpm_refresh();
        update_status_indicators();
        update_time_display();
        update_page_values();
        graph_refresh();
        weather_refresh();

        alarm_refresh();
    }

    void ui_tick()
    {
        backlight_tick();
    }
}
