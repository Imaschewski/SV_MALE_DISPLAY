#include <Arduino.h>
#include "rgb_lcd_port.h"
#include "touch.h"
#include "gt911.h"
#include "lvgl_port.h"
#include "backlight.h"
#include "ui.h"
#include "synthetic_data_provider.h"
#include "meteo_history.h"
#include "data_source.h"
#include "app_model_adapter.h"
#include <math.h>
#include <time.h>

using namespace svmale;
static AppModel app_model;
static Model ui_model;
static SyntheticDataProvider synthetic_provider;

static constexpr uint32_t FAST_TIMEOUT_MS = 3000;
static constexpr uint32_t MEDIUM_TIMEOUT_MS = 10000;
static constexpr uint32_t SLOW_TIMEOUT_MS = 15000;
static constexpr uint32_t UTC_STALE_TIMEOUT_MS = 10000;
static constexpr uint32_t N2K_STATUS_TIMEOUT_MS = 5000;
static constexpr uint32_t HALMET_STATUS_TIMEOUT_MS = 5000;
static constexpr uint32_t ALARM_STATUS_TIMEOUT_MS = 5000;
static constexpr uint32_t ALARM_KNOWN_MASK = 0x1F;

template <typename T>
static ValueValidity app_value_validity(const AppValue<T> &source, uint32_t now_ms, uint32_t timeout_ms)
{
    const ValueMetadata &metadata = source.metadata();
    if (simulation_enabled() || metadata.validity != ValueValidity::Valid)
        return metadata.validity;
    if (!metadata.has_timestamp)
        return ValueValidity::Unavailable;
    const uint32_t age_ms = now_ms - static_cast<uint32_t>(metadata.timestamp_ms);
    return age_ms > timeout_ms ? ValueValidity::Stale : ValueValidity::Valid;
}

static AppValue<float> copy_app_sample(const AppValue<float> &source, uint32_t now_ms, uint32_t timeout_ms)
{
    ValueMetadata metadata = source.metadata();
    metadata.validity = app_value_validity(source, now_ms, timeout_ms);
    if (metadata.validity == ValueValidity::Stale ||
        metadata.validity != source.metadata().validity)
        return AppValue<float>(NAN, metadata);
    return source;
}

static AppValue<float> copy_sea_state_sample(const AppValue<float> &source, uint32_t now_ms)
{
    const AppValue<float> sample = copy_app_sample(source, now_ms, MEDIUM_TIMEOUT_MS);
    ValueMetadata metadata = sample.metadata();
    switch (app_model.sea_state_status)
    {
    case SeaStateStatus::InputStale:
        metadata.validity = ValueValidity::Stale;
        break;
    case SeaStateStatus::InvalidInput:
        metadata.validity = ValueValidity::Invalid;
        break;
    case SeaStateStatus::Valid:
    case SeaStateStatus::NotEnoughData:
    case SeaStateStatus::Rebuilding:
        if (app_model.sea_state_age_s == UINT32_MAX && metadata.validity == ValueValidity::Valid)
            metadata.validity = ValueValidity::Unavailable;
        break;
    default:
        metadata.validity = ValueValidity::Unknown;
        break;
    }
    if (metadata.validity != sample.metadata().validity)
        return AppValue<float>(NAN, metadata);
    return sample;
}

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

static bool copy_app_value(const AppValue<float> &source, ValueUnit unit, float &destination,
                           uint32_t now_ms, uint32_t timeout_ms)
{
    float value;
    if (app_value_validity(source, now_ms, timeout_ms) == ValueValidity::Valid &&
        source.try_get(value) &&
        (simulation_enabled() || (source.metadata().unit == unit && isfinite(value))))
    {
        destination = value;
        return true;
    }
    if (!simulation_enabled())
        destination = NAN;
    return false;
}

static void copy_app_model_to_ui()
{
    const uint32_t now_ms = millis();
    if (!simulation_enabled()) {
        adapt_real_app_model(app_model,now_ms,ui_model);
        return;
    }
    if (simulation_enabled())
        ui_model = Model{};
    ui_model.synthetic_data = simulation_enabled();
    ui_model.meteo_valid = 0;
    ui_model.gust_simulated = false;

    // UTC base advances with local millis() since receipt; unsigned difference is wrap-safe.
    const uint32_t utc_age_ms = now_ms - app_model.utc_received_ms;
    const bool utc_fresh = app_model.utc_time_valid && utc_age_ms <= UTC_STALE_TIMEOUT_MS;
    ui_model.utc_timestamp_ms = utc_fresh ? app_model.utc_timestamp_ms + utc_age_ms : app_model.utc_timestamp_ms;
    ui_model.utc_time_valid = utc_fresh && ui_model.utc_timestamp_ms <= 253402300799999ULL;
    ui_model.local_utc_offset_minutes = app_model.local_utc_offset_minutes;
    ui_model.local_utc_offset_valid = app_model.local_utc_offset_valid;
    ui_model.local_time_valid = false;
    ui_model.local_timestamp_ms = 0;
    snprintf(ui_model.local_time, sizeof(ui_model.local_time), "--:--");
    if (ui_model.utc_time_valid && ui_model.local_utc_offset_valid)
    {
        const int64_t local_ms = static_cast<int64_t>(ui_model.utc_timestamp_ms) +
                                 static_cast<int64_t>(ui_model.local_utc_offset_minutes) * 60000;
        if (local_ms >= 0 && local_ms <= 253402300799999LL)
        {
            const time_t local_seconds = static_cast<time_t>(local_ms / 1000);
            struct tm local_parts = {};
            if (gmtime_r(&local_seconds, &local_parts) != nullptr &&
                strftime(ui_model.local_time, sizeof(ui_model.local_time), "%H:%M", &local_parts) == 5)
            {
                ui_model.local_timestamp_ms = local_ms;
                ui_model.local_time_valid = true;
            }
        }
    }

    GeoPosition position{};
    ui_model.position_valid = false;
    if (app_value_validity(app_model.position, now_ms, FAST_TIMEOUT_MS) == ValueValidity::Valid &&
        app_model.position.try_get(position) &&
        (simulation_enabled() ||
         (app_model.position.metadata().unit == ValueUnit::Degrees &&
          isfinite(position.latitude_degrees) && isfinite(position.longitude_degrees) &&
          position.latitude_degrees >= -90.0f && position.latitude_degrees <= 90.0f &&
          position.longitude_degrees >= -180.0f && position.longitude_degrees <= 180.0f)))
    {
        ui_model.latitude_degrees = position.latitude_degrees;
        ui_model.longitude_degrees = position.longitude_degrees;
        format_coordinate(position.latitude_degrees, false, ui_model.lat, sizeof(ui_model.lat));
        format_coordinate(position.longitude_degrees, true, ui_model.lon, sizeof(ui_model.lon));
        ui_model.position_valid = true;
    }
    else if (!simulation_enabled())
    {
        ui_model.latitude_degrees = NAN;
        ui_model.longitude_degrees = NAN;
        snprintf(ui_model.lat, sizeof(ui_model.lat), "--");
        snprintf(ui_model.lon, sizeof(ui_model.lon), "--");
    }

    ui_model.gps = ui_model.position_valid;
    ui_model.n2k = app_model.n2k_status_valid && app_model.n2k_status_active &&
                   static_cast<uint32_t>(now_ms - app_model.n2k_status_received_ms) <= N2K_STATUS_TIMEOUT_MS;
    ui_model.halmet = app_model.halmet_status_valid &&
                      static_cast<uint32_t>(now_ms - app_model.halmet_status_received_ms) <= HALMET_STATUS_TIMEOUT_MS;
    ui_model.alarm_status_valid = app_model.alarm_status_valid &&
                                  static_cast<uint32_t>(now_ms - app_model.alarm_status_received_ms) <= ALARM_STATUS_TIMEOUT_MS;
    ui_model.active = ui_model.alarm_status_valid ? static_cast<uint8_t>(app_model.alarm_active_mask & ALARM_KNOWN_MASK) : 0;
    ui_model.muted = ui_model.alarm_status_valid ? static_cast<uint8_t>(app_model.alarm_acknowledged_mask & ALARM_KNOWN_MASK) : 0;

    ui_model.depth_validity = app_value_validity(app_model.depth_meters, now_ms, MEDIUM_TIMEOUT_MS);
    ui_model.tws_validity = app_value_validity(app_model.wind_speed_knots, now_ms, FAST_TIMEOUT_MS);
    ui_model.twd_validity = app_value_validity(app_model.true_wind_direction_degrees, now_ms, FAST_TIMEOUT_MS);
    if (copy_app_value(app_model.humidity_percent, ValueUnit::Percent, ui_model.humidity, now_ms, MEDIUM_TIMEOUT_MS))
        ui_model.meteo_valid |= METEO_VALID_HUMIDITY;
    copy_app_value(app_model.sog_knots, ValueUnit::Knots, ui_model.sog, now_ms, FAST_TIMEOUT_MS);
    if (!copy_app_value(app_model.depth_meters, ValueUnit::Meters, ui_model.depth, now_ms, MEDIUM_TIMEOUT_MS) &&
        !simulation_enabled() && ui_model.depth_validity != ValueValidity::Stale)
        ui_model.depth_validity = ValueValidity::Unavailable;
    if (copy_app_value(app_model.wind_speed_knots, ValueUnit::Knots, ui_model.tws, now_ms, FAST_TIMEOUT_MS))
        ui_model.meteo_valid |= METEO_VALID_TWS;
    else if (!simulation_enabled() && ui_model.tws_validity != ValueValidity::Stale)
        ui_model.tws_validity = ValueValidity::Unavailable;
    if (copy_app_value(app_model.wind_gust_knots, ValueUnit::Knots, ui_model.gust, now_ms, FAST_TIMEOUT_MS))
    {
        ui_model.gust_simulated = app_model.wind_gust_knots.metadata().source == ValueSource::Synthetic;
        ui_model.meteo_valid |= METEO_VALID_GUST;
    }
    if (copy_app_value(app_model.true_wind_angle_degrees, ValueUnit::Degrees, ui_model.twa, now_ms, FAST_TIMEOUT_MS))
        ui_model.meteo_valid |= METEO_VALID_TWA;
    if (copy_app_value(app_model.true_wind_direction_degrees, ValueUnit::Degrees, ui_model.twd, now_ms, FAST_TIMEOUT_MS))
        ui_model.meteo_valid |= METEO_VALID_TWD;
    else if (!simulation_enabled() && ui_model.twd_validity != ValueValidity::Stale)
        ui_model.twd_validity = ValueValidity::Unavailable;
    if (copy_app_value(app_model.pressure_hectopascals, ValueUnit::Hectopascals, ui_model.pressure, now_ms, MEDIUM_TIMEOUT_MS))
        ui_model.meteo_valid |= METEO_VALID_PRESSURE;
    copy_app_value(app_model.engine_rpm, ValueUnit::Rpm, ui_model.rpm, now_ms, FAST_TIMEOUT_MS);
    copy_app_value(app_model.engine_hours, ValueUnit::Hours, ui_model.hours, now_ms, SLOW_TIMEOUT_MS);
    copy_app_value(app_model.engine_exhaust_temperature_celsius, ValueUnit::Celsius, ui_model.exhaust_temperature,
                   now_ms, SLOW_TIMEOUT_MS);
    if (copy_app_value(app_model.outside_temperature_celsius, ValueUnit::Celsius, ui_model.outside, now_ms, MEDIUM_TIMEOUT_MS))
        ui_model.meteo_valid |= METEO_VALID_TEMPERATURE;
    copy_app_value(app_model.diesel_percent, ValueUnit::Percent, ui_model.diesel_percent, now_ms, SLOW_TIMEOUT_MS);
    copy_app_value(app_model.diesel_liters, ValueUnit::Liters, ui_model.diesel, now_ms, SLOW_TIMEOUT_MS);
    copy_app_value(app_model.freshwater_percent, ValueUnit::Percent, ui_model.fresh_percent, now_ms, SLOW_TIMEOUT_MS);
    copy_app_value(app_model.freshwater_liters, ValueUnit::Liters, ui_model.fresh, now_ms, SLOW_TIMEOUT_MS);
    ui_model.wave_height_m = copy_sea_state_sample(app_model.wave_height_m, now_ms);
    ui_model.significant_wave_height_m = copy_sea_state_sample(app_model.significant_wave_height_m, now_ms);
    ui_model.wave_period_s = copy_sea_state_sample(app_model.wave_period_s, now_ms);
    ui_model.sea_state_trend = app_model.sea_state_trend;
    ui_model.sea_state_status = app_model.sea_state_status;
    ui_model.sea_state_age_s = app_model.sea_state_age_s;
    ui_model.roll_age_s = app_model.roll_age_s;
    ui_model.heave_m = copy_app_sample(app_model.heave_m, now_ms, FAST_TIMEOUT_MS);
    ui_model.roll_degrees = copy_app_sample(app_model.roll_degrees, now_ms, FAST_TIMEOUT_MS);
    if (ui_model.roll_age_s == UINT32_MAX &&
        ui_model.roll_degrees.metadata().validity == ValueValidity::Valid)
    {
        ValueMetadata metadata = ui_model.roll_degrees.metadata();
        metadata.validity = ValueValidity::Unavailable;
        ui_model.roll_degrees = AppValue<float>(NAN, metadata);
    }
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
    if (!simulation_enabled())
        real_data_begin();

    Serial.println("LVGL lock...");

if (lvgl_port_lock(-1)) {
    Serial.println("LVGL locked");

       ui_init();
    if (simulation_enabled())
        synthetic_provider.update(0, app_model);
    copy_app_model_to_ui();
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
    if (!simulation_enabled())
        real_data_update(app_model);
    static uint64_t last_model_second = UINT64_MAX;
    const uint64_t model_second = elapsed_ms / 1000;
    static uint32_t last_real_update = 0;
    if ((!simulation_enabled() && uint32_t(elapsed_ms-last_real_update)>=100) ||
        (simulation_enabled() && model_second != last_model_second)) {
        last_real_update=elapsed_ms;
        last_model_second = model_second;
        if (simulation_enabled())
            synthetic_provider.update(elapsed_ms, app_model);
        copy_app_model_to_ui();
        meteo_history_observe(ui_model);
        meteo_history_tick(ui_model, static_cast<uint32_t>(elapsed_ms));
        if (lvgl_port_lock(-1)) {
            ui_set_model(ui_model);
            lvgl_port_unlock();
        }
    }
    if (lvgl_port_lock(-1)) {
        ui_tick();
        lvgl_port_unlock();
    }
    delay(20);
}
