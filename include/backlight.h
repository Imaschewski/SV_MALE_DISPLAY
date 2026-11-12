#pragma once
#include "app_types.h"
namespace svmale {void backlight_init();void backlight_set_mode(BacklightMode);void backlight_set_theme(ThemeMode);void backlight_touch();void backlight_alarm(bool);void backlight_tick(void (*before_auto_off)());uint8_t backlight_day();uint8_t backlight_night();void backlight_set_level(uint8_t);BacklightMode backlight_mode();bool backlight_note_touch();uint8_t backlight_test_pwm(uint8_t percent);}
