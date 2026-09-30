#include <Arduino.h>
#include <lvgl.h>
#include <stdint.h>

#include "ui.h"
#include "backlight.h"
#include "weather_logic.h"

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

    enum PageId
    {
        PAGE_HOME = 0,
        PAGE_MOTOR,
        PAGE_TANKS,
        PAGE_GRAPHS,
        PAGE_ALARMS,
        PAGE_SETTINGS
    };

    static Model m;
    static lv_obj_t *screen = nullptr;
    static lv_obj_t *mainc = nullptr;
    static lv_obj_t *rightc = nullptr;
    static lv_obj_t *menu = nullptr;
    static lv_obj_t *alarmc = nullptr;
    static lv_obj_t *timeL = nullptr;
    static lv_obj_t *gpsStatusL = nullptr;
    static lv_obj_t *n2kStatusL = nullptr;
    static lv_obj_t *halmetStatusL = nullptr;
    static lv_obj_t *latL = nullptr;
    static lv_obj_t *lonL = nullptr;
    static lv_obj_t *drawerToggle = nullptr;
    static lv_obj_t *drawerToggleLabel = nullptr;
    static lv_obj_t *rightValueL[4] = {nullptr, nullptr, nullptr, nullptr};
    static lv_obj_t *navButtons[6] = {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr};
    static bool menu_open = true;
    static bool right_open = true;
    static int current_page = PAGE_HOME;
    static lv_font_t font18, font22, font24, font32, font48;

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
        lv_obj_set_style_bg_color(obj, lv_color_hex(color), LV_PART_MAIN);
        lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, LV_PART_MAIN);
        lv_obj_set_style_border_color(obj, lv_color_hex(COLOR_BORDER), LV_PART_MAIN);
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
        lv_obj_set_style_text_color(obj, lv_color_hex(color), LV_PART_MAIN);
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
        lv_obj_set_style_bg_color(btn, lv_color_hex(COLOR_PANEL), LV_PART_MAIN);
        lv_obj_set_style_border_color(btn, lv_color_hex(COLOR_BORDER), LV_PART_MAIN);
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

    static void set_status(lv_obj_t *label, const char *online, const char *offline, bool active)
    {
        lv_label_set_text(label, active ? online : offline);
        lv_obj_set_style_text_color(label,
                                    lv_color_hex(active ? COLOR_TEXT : COLOR_MUTED),
                                    LV_PART_MAIN);
    }

    static void set_menu_visible(bool visible)
    {
        menu_open = visible;
        const int right = current_page == PAGE_HOME ? lv_obj_get_x(rightc) : W;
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
                           right_open ? RIGHT_X : W - DRAWER_HANDLE_W);
        lv_anim_set_time(&animation, 220);
        lv_anim_set_path_cb(&animation, lv_anim_path_ease_out);
        lv_anim_set_exec_cb(&animation, drawer_anim_x);
        lv_anim_start(&animation);
    }

    static void clear_page(bool show_right)
    {
        lv_obj_clean(mainc);
        const int left = menu_open ? CONTENT_X : 0;
        const int right = show_right
                              ? (right_open ? RIGHT_X : W - DRAWER_HANDLE_W)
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
                                const char *title, const char *value)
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
        return panel;
    }

    static void show_home()
    {
        clear_page(true);
        lv_obj_t *name = mklabel(mainc, "SV Malé     call sign DJ5057",
                                 &lv_font_montserrat_48);
        lv_obj_align(name, LV_ALIGN_TOP_MID, 0, 24);
        latL = mklabel(mainc, "--°--.---' -,", &lv_font_montserrat_48);
        lv_obj_align(latL, LV_ALIGN_TOP_MID, 0, 220);
        lonL = mklabel(mainc, "---°--.---' -", &lv_font_montserrat_48);
        lv_obj_align(lonL, LV_ALIGN_TOP_MID, 0, 300);
        lv_obj_t *hint = mklabel(mainc,
                                "GPS-Anzeige wird alle 30 Sekunden aktualisiert",
                                &lv_font_montserrat_18, COLOR_MUTED);
        lv_obj_set_pos(hint, 24, 490);
    }

    static void show_motor()
    {
        clear_page(false);
        page_title("MOTOR");
        info_panel(24, 70, 390, 350, "DREHZAHL / MASCHINENSTUNDEN", "---- rpm\n---.- h");
        info_panel(450, 70, 390, 170, "DIESELTANK", "-- %\n-- l");
        info_panel(450, 260, 390, 160, "WEITERE MOTORDATEN", "NICHT VERFÜGBAR");
    }

    static void show_tanks()
    {
        clear_page(false);
        page_title("TANKSTÄNDE");
        info_panel(110, 85, 270, 390, "DIESEL", "-- %\n-- l");
        info_panel(500, 85, 270, 390, "FRISCHWASSER", "-- %\n-- l");
    }

    static lv_obj_t *graphBody = nullptr;

    static void graph_tab(lv_event_t *event)
    {
        int selected = static_cast<int>(reinterpret_cast<intptr_t>(lv_event_get_user_data(event)));
        const char *names[] = {"BAROMETER", "TWS", "TWA"};
        lv_obj_clean(graphBody);
        lv_obj_t *title = mklabel(graphBody, names[selected], &lv_font_montserrat_24);
        lv_obj_center(title);
    }

    static void show_graphs()
    {
        clear_page(false);
        page_title("GRAPHEN");
        mkbutton(mainc, "BAROMETER", 24, 64, 190, 54, graph_tab, 0);
        mkbutton(mainc, "TWS", 226, 64, 190, 54, graph_tab, 1);
        mkbutton(mainc, "TWA", 428, 64, 190, 54, graph_tab, 2);
        graphBody = lv_obj_create(mainc);
        lv_obj_set_pos(graphBody, 24, 138);
        lv_obj_set_size(graphBody, 832, 380);
        style_panel(graphBody);
        lv_obj_t *txt = mklabel(graphBody, "BAROMETER", &lv_font_montserrat_24);
        lv_obj_center(txt);
    }

    static lv_obj_t *alarmBody = nullptr;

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

    static lv_obj_t *settingsBody = nullptr;

    static void settings_tab(lv_event_t *event)
    {
        int selected = static_cast<int>(reinterpret_cast<intptr_t>(lv_event_get_user_data(event)));
        const char *content[] = {
            "HELLIGKEIT\nTAG / NACHT\nBACKLIGHT: IMMER AN / AUTOMATISCH / IMMER AUS",
            "SCHIFFSNAME\nRUFZEICHEN\nEINHEITEN",
            "HALMET: OFFLINE\nNMEA 2000: OFFLINE\nGPS: NICHT VERFÜGBAR\nVERSIONEN / FEHLERZÄHLER"};
        lv_obj_clean(settingsBody);
        lv_obj_t *txt = mklabel(settingsBody, content[selected], &lv_font_montserrat_22);
        lv_obj_set_style_text_line_space(txt, 12, LV_PART_MAIN);
        lv_obj_set_pos(txt, 24, 24);
    }

    static void show_settings()
    {
        clear_page(false);
        page_title("EINSTELLUNGEN");
        mkbutton(mainc, "DISPLAY", 24, 64, 190, 54, settings_tab, 0);
        mkbutton(mainc, "SCHIFF", 226, 64, 190, 54, settings_tab, 1);
        mkbutton(mainc, "DIAGNOSE", 428, 64, 190, 54, settings_tab, 2);
        settingsBody = lv_obj_create(mainc);
        lv_obj_set_pos(settingsBody, 24, 138);
        lv_obj_set_size(settingsBody, 832, 380);
        style_panel(settingsBody);
        lv_obj_t *txt = mklabel(settingsBody,
                                "HELLIGKEIT\nTAG / NACHT\nBACKLIGHT: IMMER AN / AUTOMATISCH / IMMER AUS",
                                &lv_font_montserrat_22);
        lv_obj_set_style_text_line_space(txt, 12, LV_PART_MAIN);
        lv_obj_set_pos(txt, 24, 24);
    }

    static void update_nav_selection()
    {
        for (int i = 0; i < 6; ++i)
        {
            lv_obj_set_style_bg_color(navButtons[i],
                                      lv_color_hex(i == current_page ? COLOR_ACTIVE : COLOR_PANEL),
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
        case PAGE_GRAPHS:
            show_graphs();
            break;
        case PAGE_ALARMS:
            show_alarms();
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

        gpsStatusL = mklabel(top, "GPS OFFLINE", &lv_font_montserrat_18, COLOR_MUTED);
        lv_obj_set_pos(gpsStatusL, 170, 18);
        n2kStatusL = mklabel(top, "N2K OFFLINE", &lv_font_montserrat_18, COLOR_MUTED);
        lv_obj_set_pos(n2kStatusL, 330, 18);
        halmetStatusL = mklabel(top, "HALMET OFFLINE", &lv_font_montserrat_18, COLOR_MUTED);
        lv_obj_set_pos(halmetStatusL, 500, 18);

        timeL = mklabel(top, "--:--", &lv_font_montserrat_24);
        lv_obj_align(timeL, LV_ALIGN_RIGHT_MID, -18, 0);
    }

    static void make_menu()
    {
        menu = lv_obj_create(screen);
        lv_obj_set_pos(menu, 0, TOP);
        lv_obj_set_size(menu, NAV, CONTENT_H);
        style_panel(menu);

        const char *names[] = {"HOME", "MOTOR", "TANKSTÄNDE", "GRAPHEN", "ALARME", "EINSTELLUNGEN"};
        for (int i = 0; i < 6; ++i)
        {
            navButtons[i] = mkbutton(menu, names[i], 0, i * 90, NAV, 90,
                                     nav_click, static_cast<intptr_t>(i));
        }
    }

    static void make_content()
    {
        mainc = lv_obj_create(screen);
        lv_obj_set_pos(mainc, CONTENT_X, CONTENT_Y);
        lv_obj_set_size(mainc, CONTENT_W, CONTENT_H);
        style_panel(mainc, COLOR_BG);

        rightc = lv_obj_create(screen);
        lv_obj_set_pos(rightc, RIGHT_X, CONTENT_Y);
        lv_obj_set_size(rightc, RIGHT_W, CONTENT_H);
        style_panel(rightc);

        const char *names[] = {"SOG", "TIEFE", "TWS", "TWD"};
        const char *values[] = {"--.- kn", "--.- m", "--.- kn", "---°"};
        for (int i = 0; i < 4; ++i)
        {
            lv_obj_t *box = lv_obj_create(rightc);
            lv_obj_set_pos(box, 0, i * 136);
            lv_obj_set_size(box, RIGHT_W, 136);
            style_panel(box);
            lv_obj_t *name = mklabel(box, names[i], &lv_font_montserrat_18, COLOR_MUTED);
            lv_obj_set_pos(name, 12, 10);
            rightValueL[i] = mklabel(box, values[i], &lv_font_montserrat_32);
            lv_obj_align(rightValueL[i], LV_ALIGN_CENTER, 0, 12);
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
        lv_obj_t *txt = mklabel(alarmc, alarm_text(front), &lv_font_montserrat_48);
        lv_obj_set_style_text_align(txt, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
        lv_obj_center(txt);
        mkbutton(alarmc, "HORN QUITTIEREN", 260, 420, 504, 100, ack);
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
        set_menu_visible(true);
    }

    void ui_set_model(const Model &value)
    {
        m = value;
        lv_label_set_text(timeL, m.time);
        set_status(gpsStatusL, "GPS ONLINE", "GPS OFFLINE", m.gps);
        set_status(n2kStatusL, "N2K ONLINE", "N2K OFFLINE", m.n2k);
        set_status(halmetStatusL, "HALMET ONLINE", "HALMET OFFLINE", m.halmet);

        if (current_page == PAGE_HOME && latL != nullptr && lonL != nullptr)
        {
            if (m.n2k)
            {
                char latitude[sizeof(m.lat) + 2];
                snprintf(latitude, sizeof(latitude), "%s,", m.lat);
                lv_label_set_text(latL, latitude);
                lv_label_set_text(lonL, m.lon);
            }
            else
            {
                lv_label_set_text(latL, "--°--.---' -,");
                lv_label_set_text(lonL, "---°--.---' -");
            }
        }

        char value_text[32];
snprintf(value_text, sizeof(value_text), "%.1f kn", m.tws);
if (rightValueL[2] != nullptr)
    lv_label_set_text(rightValueL[2], value_text);

snprintf(value_text, sizeof(value_text), "%.0f°", m.twa);
if (rightValueL[3] != nullptr)
    lv_label_set_text(rightValueL[3], value_text);

        alarm_refresh();
    }

    void ui_tick()
    {
        backlight_tick();
    }
}
