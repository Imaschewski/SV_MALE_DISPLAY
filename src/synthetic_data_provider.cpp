#include "synthetic_data_provider.h"
#include <Arduino.h>
#include <math.h>

namespace svmale
{
    namespace
    {
        constexpr uint64_t SYNTHETIC_EPOCH_MS = 1790899200000ULL;

        ValueMetadata metadata(ValueUnit unit, uint64_t elapsed_ms)
        {
            return ValueMetadata(unit, ValueValidity::Valid, ValueSource::Synthetic,
                                 elapsed_ms, true);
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
        // Slow synthetic true-wind base trend (8..18 kn over 2 h).
        float wind_base(uint64_t seconds)
        {
            return 8.0f + 10.0f * triangle(seconds, 7200);
        }

        // Visual simulation only. This does not constitute a measured standards-based gust.
        // Continuous gust-speed series: close to the base trend (+0.3..1.0 kn) and never below it. Deterministic
        // events (repeatable after restart, 3-7 min apart, 3-20 s long, +3..9 kn) lift it clearly upward.
        // The qualification against a 10-minute mean is a separate future concept and is not simulated here.
        bool simulated_gust(uint64_t seconds, float &gust_knots)
        {
            gust_knots = wind_base(seconds) + 0.3f + ((seconds * 7) % 8) * 0.1f;
            uint64_t start = 60;
            for (uint32_t n = 0;; ++n)
            {
                uint32_t h = (n + 1) * 2654435761u;
                h ^= h >> 15;
                h *= 2246822519u;
                h ^= h >> 13;
                const uint32_t interval = 180 + h % 241;
                const uint32_t duration = 3 + (h >> 8) % 18;
                const float addition = 3.0f + ((h >> 16) % 61) / 10.0f;
                if (seconds < start)
                    return true;
                if (seconds < start + duration)
                {
                    const float position = static_cast<float>(seconds - start) / duration;
                    const float shape = 1.0f - 0.3f * fabsf(2.0f * position - 1.0f);
                    gust_knots = wind_base(seconds) + addition * shape + 0.3f;
                    return true;
                }
                start += interval;
            }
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
        const uint64_t sample_time = millis();
        model.n2k_status_active = true;
        model.n2k_status_valid = true;
        model.n2k_status_received_ms = static_cast<uint32_t>(sample_time);
        model.halmet_status_valid = true;
        model.halmet_status_received_ms = static_cast<uint32_t>(sample_time);
        model.alarm_status_valid = true;
        model.alarm_active_mask = 0;
        // One-shot synthetic alarm test for alarm/backlight interaction.
        constexpr bool SYNTHETIC_ALARM_TEST_ENABLED = true;
        if (SYNTHETIC_ALARM_TEST_ENABLED && seconds >= 35 && seconds < 45)
        {
            model.alarm_active_mask = 1U << static_cast<uint8_t>(Alarm::Fire);
            if (seconds >= 40)
                model.alarm_active_mask |= 1U << static_cast<uint8_t>(Alarm::Bilge);
        }
        static bool fire_was_active = false;
        const bool fire_active = model.alarm_active_mask != 0;
        if (fire_active != fire_was_active)
        {
            if (fire_active)
                Serial.println("ALARM TEST FIRE ON");
            else
                Serial.println("ALARM TEST FIRE OFF");
            fire_was_active = fire_active;
        }
        model.alarm_acknowledged_mask = 0;
        model.alarm_status_received_ms = static_cast<uint32_t>(sample_time);

        const float latitude = 60.1230f + route_step * 0.000023f;
        const float longitude = 24.9870f + route_step * 0.000046f;
        const float synthetic_depth = 2.0f + static_cast<float>(route_step) / 60.0f;
        // 2026-10-02 00:00 UTC, Helsinki test position: EEST (UTC+03:00).
        model.utc_timestamp_ms = SYNTHETIC_EPOCH_MS + elapsed_ms;
        model.utc_time_valid = true;
        model.utc_received_ms = static_cast<uint32_t>(sample_time);
        model.local_utc_offset_minutes = 180;
        model.local_utc_offset_valid = true;
        model.position = sample(GeoPosition{latitude, longitude}, ValueUnit::Degrees, sample_time);
        model.sog_knots = sample(4.8f + (seconds % 9) * 0.15f, ValueUnit::Knots, sample_time);
        model.depth_meters = sample(synthetic_depth, ValueUnit::Meters, sample_time);
        model.wind_speed_knots = sample(wind_base(seconds), ValueUnit::Knots, sample_time);
        float gust_knots = 0.0f;
        simulated_gust(seconds, gust_knots);
        model.wind_gust_knots = sample(gust_knots, ValueUnit::Knots, sample_time);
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
        // UI-only 300-s cycle: startup, three trends, stale, rebuild, unavailable, invalid, recovery.
        const uint32_t sea_phase = static_cast<uint32_t>(seconds % 300);
        ValueValidity wave_quality = ValueValidity::Valid;
        ValueValidity statistics_quality = ValueValidity::Valid;
        ValueValidity roll_quality = ValueValidity::Valid;
        model.sea_state_status = SeaStateStatus::Valid;
        model.sea_state_trend = SeaStateTrend::Stable;
        if (sea_phase < 12)
        {
            model.sea_state_status = SeaStateStatus::NotEnoughData;
            model.sea_state_trend = SeaStateTrend::Unknown;
            wave_quality = sea_phase < 6 ? ValueValidity::Unavailable : ValueValidity::Valid;
            statistics_quality = ValueValidity::Unavailable;
        }
        else if (sea_phase < 90)
            model.sea_state_trend = SeaStateTrend::Increasing;
        else if (sea_phase >= 150 && sea_phase < 210)
            model.sea_state_trend = SeaStateTrend::Decreasing;
        else if (sea_phase >= 210 && sea_phase < 225)
        {
            model.sea_state_status = SeaStateStatus::InputStale;
            model.sea_state_trend = SeaStateTrend::Unknown;
            wave_quality = statistics_quality = ValueValidity::Stale;
        }
        else if (sea_phase >= 225 && sea_phase < 237)
        {
            model.sea_state_status = SeaStateStatus::Rebuilding;
            model.sea_state_trend = SeaStateTrend::Unknown;
            wave_quality = sea_phase < 231 ? ValueValidity::Unavailable : ValueValidity::Valid;
            statistics_quality = ValueValidity::Unavailable;
        }
        else if (sea_phase >= 237 && sea_phase < 249)
        {
            model.sea_state_status = SeaStateStatus::NotEnoughData;
            model.sea_state_trend = SeaStateTrend::Unknown;
            wave_quality = statistics_quality = ValueValidity::Unavailable;
            roll_quality = sea_phase < 243 ? ValueValidity::Unavailable : ValueValidity::Stale;
        }
        else if (sea_phase >= 249 && sea_phase < 261)
        {
            model.sea_state_status = SeaStateStatus::InvalidInput;
            model.sea_state_trend = SeaStateTrend::Unknown;
            wave_quality = statistics_quality = roll_quality = ValueValidity::Invalid;
        }

        const uint64_t wave_seconds = seconds / 6 * 6;
        const uint32_t wave_phase = static_cast<uint32_t>(wave_seconds % 300);
        const float simulated_hs = wave_phase < 12 ? 0.8f :
            (wave_phase < 90 ? 0.8f + 0.6f * (wave_phase - 12) / 78.0f :
             (wave_phase < 150 ? 1.4f :
              (wave_phase < 210 ? 1.4f - 0.6f * (wave_phase - 150) / 60.0f : 0.8f)));
        ValueMetadata wave_metadata = metadata(ValueUnit::Meters, sample_time);
        wave_metadata.validity = wave_quality;
        model.wave_height_m = AppValue<float>(simulated_hs + 0.15f * sinf(wave_seconds * 0.7f),
                                              wave_metadata);
        ValueMetadata statistics_metadata = metadata(ValueUnit::Meters, sample_time);
        statistics_metadata.validity = statistics_quality;
        model.significant_wave_height_m = AppValue<float>(simulated_hs, statistics_metadata);
        statistics_metadata.unit = ValueUnit::Seconds;
        model.wave_period_s = AppValue<float>(5.0f + triangle(wave_seconds, 180), statistics_metadata);
        static uint64_t last_wave_seconds = UINT64_MAX;
        static uint64_t last_roll_seconds = UINT64_MAX;
        if (wave_quality == ValueValidity::Valid)
            last_wave_seconds = wave_seconds;
        if (roll_quality == ValueValidity::Valid)
            last_roll_seconds = seconds;
        model.sea_state_age_s = last_wave_seconds == UINT64_MAX ? UINT32_MAX :
            static_cast<uint32_t>(seconds - last_wave_seconds);
        model.roll_age_s = last_roll_seconds == UINT64_MAX ? UINT32_MAX :
            static_cast<uint32_t>(seconds - last_roll_seconds);
        model.heave_m = sample(0.35f * sinf(seconds * 1.04719755f), ValueUnit::Meters, sample_time);
        ValueMetadata roll_metadata = metadata(ValueUnit::Degrees, sample_time);
        roll_metadata.validity = roll_quality;
        model.roll_degrees = AppValue<float>(12.0f * sinf(seconds * 0.39269908f), roll_metadata);
        return true;
    }
}