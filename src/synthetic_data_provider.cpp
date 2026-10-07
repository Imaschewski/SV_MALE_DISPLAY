#include "synthetic_data_provider.h"

namespace svmale
{
    namespace
    {
        constexpr uint64_t SYNTHETIC_EPOCH_MS = 1790899200000ULL;

        ValueMetadata metadata(ValueUnit unit, uint64_t elapsed_ms)
        {
            return ValueMetadata(unit, ValueValidity::Valid, ValueSource::Synthetic,
                                 SYNTHETIC_EPOCH_MS + elapsed_ms, true);
        }

        // Triangle 0..1 with the given full period in seconds.
        float triangle(uint64_t seconds, uint32_t period_s)
        {
            const uint32_t p = static_cast<uint32_t>(seconds % period_s);
            const uint32_t half = period_s / 2;
            return (p <= half ? p : period_s - p) / static_cast<float>(half);
        }

        template <typename T>
        AppValue<T> sample(T value, ValueUnit unit, uint64_t elapsed_ms)
        {
            return AppValue<T>(value, metadata(unit, elapsed_ms));
        }
    }

    bool SyntheticDataProvider::update(uint64_t elapsed_ms, AppModel &model)
    {
        const uint64_t seconds = elapsed_ms / 1000;
        if (seconds == last_sample_)
            return false;
        last_sample_ = seconds;

        const uint32_t phase = static_cast<uint32_t>(seconds % 120);
        const uint32_t route_step = phase <= 60 ? phase : 120 - phase;
        const uint64_t sample_time = elapsed_ms;

        const float latitude = 60.1230f + route_step * 0.000023f;
        const float longitude = 24.9870f + route_step * 0.000046f;
        const float synthetic_depth = 2.0f + static_cast<float>(route_step) / 60.0f;
        model.position = sample(GeoPosition{latitude, longitude}, ValueUnit::Degrees, sample_time);
        model.sog_knots = sample(4.8f + (seconds % 9) * 0.15f, ValueUnit::Knots, sample_time);
        model.depth_meters = sample(synthetic_depth, ValueUnit::Meters, sample_time);
        model.wind_speed_knots = sample(8.0f + 10.0f * triangle(seconds, 7200), ValueUnit::Knots, sample_time);
        model.wind_gust_knots = sample(10.5f + 10.0f * triangle(seconds, 7200), ValueUnit::Knots, sample_time);
        model.true_wind_angle_degrees = sample(static_cast<float>((340 + seconds / 40) % 360), ValueUnit::Degrees, sample_time);
        model.true_wind_direction_degrees = sample(218.0f + 20.0f * triangle(seconds, 10800), ValueUnit::Degrees, sample_time);

        model.pressure_hectopascals = sample(1004.0f + 12.0f * triangle(seconds, 21600),
                                             ValueUnit::Hectopascals, sample_time);
        model.humidity_percent = sample(55.0f + 25.0f * triangle(seconds, 18000), ValueUnit::Percent, sample_time);

        model.engine_rpm = sample(1450.0f + (seconds % 7) * 50.0f, ValueUnit::Rpm, sample_time);
        model.engine_hours = sample(1234.5f + seconds / 3600.0f, ValueUnit::Hours, sample_time);
        model.engine_exhaust_temperature_celsius = sample(345.0f + (seconds % 10) * 0.5f,
                                                          ValueUnit::Celsius, sample_time);
        model.outside_temperature_celsius = sample(16.0f + 4.0f * triangle(seconds, 28800),
                                                    ValueUnit::Celsius, sample_time);
        model.diesel_percent = sample(68.0f - (seconds % 600) * 0.01f,
                                      ValueUnit::Percent, sample_time);
        model.diesel_liters = sample(136.0f - (seconds % 600) * 0.02f,
                                     ValueUnit::Liters, sample_time);
        model.freshwater_percent = sample(54.0f - (seconds % 1200) * 0.002f,
                                          ValueUnit::Percent, sample_time);
        model.freshwater_liters = sample(81.0f - (seconds % 1200) * 0.005f,
                                         ValueUnit::Liters, sample_time);
        return true;
    }
}