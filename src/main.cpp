#include <Arduino.h>
#include "rgb_lcd_port.h"
#include "touch.h"
#include "gt911.h"
#include "lvgl_port.h"
#include "backlight.h"
#include "ui.h"
#include "synthetic_data_provider.h"
#include "meteo_history.h"

using namespace svmale;
static AppModel app_model;
static Model ui_model;
static SyntheticDataProvider synthetic_provider;

static void format_coordinate(float coordinate, bool longitude, char *output, size_t output_size)
{
    const float absolute = coordinate < 0.0f ? -coordinate : coordinate;
    const unsigned degrees = static_cast<unsigned>(absolute);
    const float minutes = (absolute - degrees) * 60.0f;
    const char hemisphere = longitude ? (coordinate < 0.0f ? 'W' : 'E')
                                      : (coordinate < 0.0f ? 'S' : 'N');
    snprintf(output, output_size, longitude ? "%03u°%06.3f' %c" : "%02u°%06.3f' %c",
             degrees, minutes, hemisphere);
}

static void copy_synthetic_model_to_ui()
{
    ui_model = Model{};
    ui_model.synthetic_data = true;

    GeoPosition position{};
    if (app_model.position.try_get(position))
    {
        ui_model.latitude_degrees = position.latitude_degrees;
        ui_model.longitude_degrees = position.longitude_degrees;
        format_coordinate(position.latitude_degrees, false, ui_model.lat, sizeof(ui_model.lat));
        format_coordinate(position.longitude_degrees, true, ui_model.lon, sizeof(ui_model.lon));
        ui_model.position_valid = true;
    }

    float value = 0.0f;
    ui_model.depth_validity = app_model.depth_meters.metadata().validity;
    ui_model.tws_validity = app_model.wind_speed_knots.metadata().validity;
    ui_model.twd_validity = app_model.true_wind_direction_degrees.metadata().validity;
    if (app_model.humidity_percent.try_get(value)) { ui_model.humidity = value; ui_model.meteo_valid |= METEO_VALID_HUMIDITY; }
    if (app_model.sog_knots.try_get(value)) ui_model.sog = value;
    if (app_model.depth_meters.try_get(value)) ui_model.depth = value;
    if (app_model.wind_speed_knots.try_get(value)) { ui_model.tws = value; ui_model.meteo_valid |= METEO_VALID_TWS; }
    // Real upstream gust stays invalid until HALMET delivers a defined DWD-compatible value; only simulated gust is accepted.
    if (app_model.wind_gust_knots.try_get(value) &&
        app_model.wind_gust_knots.metadata().source == ValueSource::Synthetic)
    {
        ui_model.gust = value;
        ui_model.gust_simulated = true;
        ui_model.meteo_valid |= METEO_VALID_GUST;
    }
    if (app_model.true_wind_angle_degrees.try_get(value)) { ui_model.twa = value; ui_model.meteo_valid |= METEO_VALID_TWA; }
    if (app_model.true_wind_direction_degrees.try_get(value)) { ui_model.twd = value; ui_model.meteo_valid |= METEO_VALID_TWD; }
    if (app_model.pressure_hectopascals.try_get(value)) { ui_model.pressure = value; ui_model.meteo_valid |= METEO_VALID_PRESSURE; }
    if (app_model.engine_rpm.try_get(value)) ui_model.rpm = value;
    if (app_model.engine_hours.try_get(value)) ui_model.hours = value;
    if (app_model.engine_exhaust_temperature_celsius.try_get(value)) ui_model.exhaust_temperature = value;
    if (app_model.outside_temperature_celsius.try_get(value)) { ui_model.outside = value; ui_model.meteo_valid |= METEO_VALID_TEMPERATURE; }
    if (app_model.diesel_percent.try_get(value)) ui_model.diesel_percent = value;
    if (app_model.diesel_liters.try_get(value)) ui_model.diesel = value;
    if (app_model.freshwater_percent.try_get(value)) ui_model.fresh_percent = value;
    if (app_model.freshwater_liters.try_get(value)) ui_model.fresh = value;
}

void setup() {
    Serial.begin(115200);
    delay(1000);
    Serial.printf("START reset_reason=%d\n", (int)esp_reset_reason()); // TEMP DIAG

    Serial.println("LCD init...");
    auto lcd = waveshare_esp32_s3_rgb_lcd_init();
    Serial.println("LCD OK");

    Serial.println("Touch init...");
    auto tp = touch_gt911_init();
    Serial.println("Touch OK");

    meteo_history_init();
    Serial.println("LVGL init...");
    lvgl_port_init(lcd, tp);
    Serial.println("LVGL OK");

    Serial.println("Backlight init...");
    backlight_init();
    Serial.println("Backlight OK");

    Serial.println("LVGL lock...");

if (lvgl_port_lock(-1)) {
    Serial.println("LVGL locked");

       ui_init();
    synthetic_provider.update(0, app_model);
    copy_synthetic_model_to_ui();
    ui_set_model(ui_model);

    Serial.println("UI OK");

    lvgl_port_unlock();
    Serial.println("LVGL unlocked");
} else {
    Serial.println("LVGL LOCK FAILED");
}
}

void loop(){
    const uint64_t elapsed_ms = millis();
    if (synthetic_provider.update(elapsed_ms, app_model)) {
        copy_synthetic_model_to_ui();
        meteo_history_observe(ui_model);
        meteo_history_tick(ui_model, static_cast<uint32_t>(elapsed_ms));
        if (lvgl_port_lock(-1)) {
            ui_set_model(ui_model);
            lvgl_port_unlock();
        }
    }
    ui_tick();
    delay(20);
}

