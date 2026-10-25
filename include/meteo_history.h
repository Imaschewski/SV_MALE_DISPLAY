#pragma once
#include <stddef.h>
#include <stdint.h>

#include "app_types.h"

namespace svmale
{
    // Display-local meteorological short-term history: RAM only, 1 sample/min, 36 h.
    constexpr uint16_t METEO_HISTORY_CAPACITY = 2160;
    constexpr uint16_t METEO_PERIOD_MAX_MIN = 1440;
    constexpr int16_t METEO_SNAPSHOT_INVALID = INT16_MIN;

    enum MeteoValidBit : uint8_t
    {
        METEO_VALID_PRESSURE = 1 << 0,
        METEO_VALID_TEMPERATURE = 1 << 1,
        METEO_VALID_HUMIDITY = 1 << 2,
        METEO_VALID_TWS = 1 << 3,
        METEO_VALID_GUST = 1 << 4,
        METEO_VALID_TWA = 1 << 5,
        METEO_VALID_TWD = 1 << 6,
        METEO_VALID_WAVE = 1 << 7,
    };

    enum class MeteoField : uint8_t
    {
        Pressure,    // 0.1 hPa
        Temperature, // 0.1 degC
        Humidity,    // whole %
        Tws,         // 0.1 kn
        Gust,        // 0.1 kn
        Twa,         // whole degrees 0..359
        Twd,         // whole degrees 0..359
        Wave,        // 0.1 m
    };

    struct MeteoHistorySample
    {
        int16_t pressure_dhpa;
        int16_t temp_dc;
        uint16_t tws_dkn;
        uint16_t gust_dkn;
        uint16_t twa_deg;
        uint16_t twd_deg;
        int16_t wave_dm;
        uint8_t humidity_pct;
        uint8_t valid; // MeteoValidBit mask; value fields are ignored when their bit is clear
    };

    void meteo_history_init();
    void meteo_history_clear();

    // Feeds the one-minute gust accumulator with every valid supplied gust (highest value wins).
    // Call at the supply rate, independent of the minute tick. The display never derives a gust itself.
    void meteo_history_observe(const Model &model);

    // Highest gust (0.1 kn) accumulated in the minute that is not yet committed.
    bool meteo_history_gust_pending(int16_t &dkn);

    // Stores at most one sample per 60 s (first call stores immediately). Missed minutes become invalid slots.
    bool meteo_history_tick(const Model &model, uint32_t now_ms);

    uint16_t meteo_history_count();

    // Copy of the sample minutes_ago minutes before the newest one (0 = newest).
    bool meteo_history_get(uint16_t minutes_ago, MeteoHistorySample &out);

    // Oldest -> newest copy of one field over the last `minutes` (<= METEO_PERIOD_MAX_MIN) into out[0..minutes-1].
    // out[minutes-1] is the newest slot; unavailable or invalid slots are METEO_SNAPSHOT_INVALID.
    // The lock is held only for the copy.
    bool meteo_history_snapshot(MeteoField field, uint16_t minutes, int16_t *out);

    // Same as above for two fields from one locked pass, so both series stay time-aligned.
    bool meteo_history_snapshot2(MeteoField field_a, int16_t *out_a, MeteoField field_b, int16_t *out_b, uint16_t minutes);

    // Value approximately minutes_ago minutes back (nearest valid slot within +-tolerance_min), e.g. 0, 60, 180, 720, 1440.
    bool meteo_history_at(MeteoField field, uint16_t minutes_ago, uint16_t tolerance_min, int16_t &value);

    // Scaling helper on a snapshot (no locking needed).
    bool meteo_snapshot_minmax(const int16_t *data, uint16_t count, int16_t &lo, int16_t &hi);
}
