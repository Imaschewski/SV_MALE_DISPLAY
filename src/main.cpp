#include <Arduino.h>
#include "rgb_lcd_port.h"
#include "touch.h"
#include "gt911.h"
#include "lvgl_port.h"
#include "backlight.h"
#include "ui.h"
using namespace svmale;static Model model;
void setup() {
    Serial.begin(115200);
    delay(1000);
    Serial.println("START");

    Serial.println("LCD init...");
    auto lcd = waveshare_esp32_s3_rgb_lcd_init();
    Serial.println("LCD OK");

    Serial.println("Touch init...");
    auto tp = touch_gt911_init();
    Serial.println("Touch OK");

    Serial.println("LVGL init...");
    lvgl_port_init(lcd, tp);
    Serial.println("LVGL OK");

    Serial.println("Backlight init...");
    backlight_init();
    Serial.println("Backlight OK");

    Serial.println("LVGL lock...");

if (lvgl_port_lock(-1)) {
    Serial.println("LVGL locked");

    lv_obj_set_style_bg_color(
        lv_screen_active(),
        lv_color_hex(0xFF0000),
        0
    );

    lv_obj_invalidate(lv_screen_active());
    Serial.println("RED SCREEN");

    lvgl_port_unlock();
    Serial.println("LVGL unlocked");
} else {
    Serial.println("LVGL LOCK FAILED");
}
}

void loop(){ui_tick();delay(20);}

