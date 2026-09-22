#include <Arduino.h>
#include "rgb_lcd_port.h"
#include "touch.h"
#include "gt911.h"
#include "lvgl_port.h"
#include "backlight.h"
#include "ui.h"
using namespace svmale;static Model model;
void setup(){Serial.begin(115200);auto lcd=waveshare_esp32_s3_rgb_lcd_init();auto tp=touch_gt911_init();lvgl_port_init(lcd,tp);backlight_init();ui_init();strcpy(model.time,"12:48");strcpy(model.lat,"54Â° 12.345' N");strcpy(model.lon,"010Â° 22.456' E");model.halmet=model.n2k=model.gps=true;model.pressure=1013.2;ui_set_model(model);}
void loop(){ui_tick();delay(20);}

