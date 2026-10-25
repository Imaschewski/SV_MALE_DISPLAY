#include "meteo_history.h"

#include <Arduino.h>
#include <math.h>
#include <string.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

namespace svmale
{
    namespace
    {
        constexpr uint32_t SAMPLE_INTERVAL_MS = 60000;

        MeteoHistorySample ring[METEO_HISTORY_CAPACITY];
        uint16_t head = 0;  // next write slot
        uint16_t count = 0; // stored samples
        uint32_t last_tick_ms = 0;
        bool have_tick = false;
        uint16_t pending_gust_dkn = 0; // highest supplied gust of the current minute
        bool pending_gust_valid = false;
        StaticSemaphore_t mutex_storage;
        SemaphoreHandle_t mutex = nullptr;

        bool lock()
        {
            return mutex != nullptr && xSemaphoreTake(mutex, pdMS_TO_TICKS(50)) == pdTRUE;
        }

        void unlock()
        {
            xSemaphoreGive(mutex);
        }

        bool scale(float value, float factor, float lo, float hi, int32_t &out)
        {
            if (isnan(value) || value < lo || value > hi)
                return false;
            out = static_cast<int32_t>(lroundf(value * factor));
            return true;
        }

        uint16_t angle(float value)
        {
            float a = fmodf(value, 360.0f);
            if (a < 0.0f)
                a += 360.0f;
            const int32_t d = lroundf(a);
            return static_cast<uint16_t>(d >= 360 ? 0 : d);
        }

        MeteoHistorySample build(const Model &model)
        {
            MeteoHistorySample s{};
            int32_t v = 0;
            if ((model.meteo_valid & METEO_VALID_PRESSURE) && scale(model.pressure, 10.0f, 800.0f, 1100.0f, v))
            {
                s.pressure_dhpa = static_cast<int16_t>(v);
                s.valid |= METEO_VALID_PRESSURE;
            }
            if ((model.meteo_valid & METEO_VALID_TEMPERATURE) && scale(model.outside, 10.0f, -60.0f, 80.0f, v))
            {
                s.temp_dc = static_cast<int16_t>(v);
                s.valid |= METEO_VALID_TEMPERATURE;
            }
            if ((model.meteo_valid & METEO_VALID_HUMIDITY) && scale(model.humidity, 1.0f, 0.0f, 100.0f, v))
            {
                s.humidity_pct = static_cast<uint8_t>(v);
                s.valid |= METEO_VALID_HUMIDITY;
            }
            if ((model.meteo_valid & METEO_VALID_TWS) && scale(model.tws, 10.0f, 0.0f, 300.0f, v))
            {
                s.tws_dkn = static_cast<uint16_t>(v);
                s.valid |= METEO_VALID_TWS;
            }
            if ((model.meteo_valid & METEO_VALID_TWA) && !isnan(model.twa))
            {
                s.twa_deg = angle(model.twa);
                s.valid |= METEO_VALID_TWA;
            }
            if ((model.meteo_valid & METEO_VALID_TWD) && !isnan(model.twd))
            {
                s.twd_deg = angle(model.twd);
                s.valid |= METEO_VALID_TWD;
            }
            float wave;
            if (model.significant_wave_height_m.try_get(wave) &&
                model.significant_wave_height_m.metadata().unit == ValueUnit::Meters &&
                scale(wave, 10.0f, 0.0f, 3276.7f, v))
            {
                s.wave_dm = static_cast<int16_t>(v);
                s.valid |= METEO_VALID_WAVE;
            }
            return s;
        }

        void push(const MeteoHistorySample &s)
        {
            ring[head] = s;
            head = static_cast<uint16_t>((head + 1) % METEO_HISTORY_CAPACITY);
            if (count < METEO_HISTORY_CAPACITY)
                ++count;
        }

        uint8_t field_bit(MeteoField f)
        {
            return static_cast<uint8_t>(1u << static_cast<uint8_t>(f));
        }

        int16_t extract(const MeteoHistorySample &s, MeteoField f)
        {
            if (!(s.valid & field_bit(f)))
                return METEO_SNAPSHOT_INVALID;
            switch (f)
            {
            case MeteoField::Pressure:
                return s.pressure_dhpa;
            case MeteoField::Temperature:
                return s.temp_dc;
            case MeteoField::Humidity:
                return s.humidity_pct;
            case MeteoField::Tws:
                return static_cast<int16_t>(s.tws_dkn);
            case MeteoField::Gust:
                return static_cast<int16_t>(s.gust_dkn);
            case MeteoField::Twa:
                return static_cast<int16_t>(s.twa_deg);
            case MeteoField::Wave:
                return s.wave_dm;
            default:
                return static_cast<int16_t>(s.twd_deg);
            }
        }

        // Caller holds the lock and guarantees age < count.
        const MeteoHistorySample &at_age(uint16_t age)
        {
            return ring[(head + METEO_HISTORY_CAPACITY - 1 - age) % METEO_HISTORY_CAPACITY];
        }
    }

    void meteo_history_init()
    {
        if (mutex == nullptr)
            mutex = xSemaphoreCreateMutexStatic(&mutex_storage);
        meteo_history_clear();
    }

    void meteo_history_clear()
    {
        if (!lock())
            return;
        head = 0;
        count = 0;
        have_tick = false;
        pending_gust_valid = false;
        pending_gust_dkn = 0;
        unlock();
    }

    void meteo_history_observe(const Model &model)
    {
        int32_t v = 0;
        if (!(model.meteo_valid & METEO_VALID_GUST) || !scale(model.gust, 10.0f, 0.0f, 300.0f, v) || !lock())
            return;
        if (!pending_gust_valid || v > pending_gust_dkn)
            pending_gust_dkn = static_cast<uint16_t>(v);
        pending_gust_valid = true;
        unlock();
    }

    bool meteo_history_gust_pending(int16_t &dkn)
    {
        if (!lock())
            return false;
        const bool ok = pending_gust_valid;
        if (ok)
            dkn = static_cast<int16_t>(pending_gust_dkn);
        unlock();
        return ok;
    }

    bool meteo_history_tick(const Model &model, uint32_t now_ms)
    {
        MeteoHistorySample sample = build(model);
        if (!lock())
            return false;
        // The minute maximum, not the value at the sampling instant; invalid if none was supplied.
        if (pending_gust_valid)
        {
            sample.gust_dkn = pending_gust_dkn;
            sample.valid |= METEO_VALID_GUST;
        }
        bool stored = false;
        if (!have_tick)
        {
            push(sample);
            last_tick_ms = now_ms;
            have_tick = true;
            stored = true;
        }
        else
        {
            const uint32_t minutes = static_cast<uint32_t>(now_ms - last_tick_ms) / SAMPLE_INTERVAL_MS;
            if (minutes >= 1)
            {
                // Missed minutes are kept as invalid slots so the time axis stays honest.
                const uint32_t missed = minutes - 1;
                if (missed >= METEO_HISTORY_CAPACITY)
                {
                    head = 0;
                    count = 0;
                }
                else
                {
                    const MeteoHistorySample gap{};
                    for (uint32_t i = 0; i < missed; ++i)
                        push(gap);
                }
                push(sample);
                last_tick_ms += minutes * SAMPLE_INTERVAL_MS;
                stored = true;
            }
        }
        if (stored)
        {
            pending_gust_valid = false;
            pending_gust_dkn = 0;
        }
        unlock();
        return stored;
    }

    uint16_t meteo_history_count()
    {
        if (!lock())
            return 0;
        const uint16_t c = count;
        unlock();
        return c;
    }

    bool meteo_history_get(uint16_t minutes_ago, MeteoHistorySample &out)
    {
        if (!lock())
            return false;
        const bool ok = minutes_ago < count;
        if (ok)
            out = at_age(minutes_ago);
        unlock();
        return ok;
    }

    bool meteo_history_snapshot(MeteoField field, uint16_t minutes, int16_t *out)
    {
        if (out == nullptr || minutes == 0 || minutes > METEO_PERIOD_MAX_MIN || !lock())
            return false;
        for (uint16_t i = 0; i < minutes; ++i)
        {
            const uint16_t age = static_cast<uint16_t>(minutes - 1 - i);
            out[i] = age < count ? extract(at_age(age), field) : METEO_SNAPSHOT_INVALID;
        }
        unlock();
        return true;
    }

    bool meteo_history_snapshot2(MeteoField field_a, int16_t *out_a, MeteoField field_b, int16_t *out_b, uint16_t minutes)
    {
        if (out_a == nullptr || out_b == nullptr || minutes == 0 || minutes > METEO_PERIOD_MAX_MIN || !lock())
            return false;
        for (uint16_t i = 0; i < minutes; ++i)
        {
            const uint16_t age = static_cast<uint16_t>(minutes - 1 - i);
            const bool stored = age < count;
            out_a[i] = stored ? extract(at_age(age), field_a) : METEO_SNAPSHOT_INVALID;
            out_b[i] = stored ? extract(at_age(age), field_b) : METEO_SNAPSHOT_INVALID;
        }
        unlock();
        return true;
    }
    bool meteo_history_at(MeteoField field, uint16_t minutes_ago, uint16_t tolerance_min, int16_t &value)
    {
        if (!lock())
            return false;
        bool ok = false;
        for (uint16_t d = 0; d <= tolerance_min && !ok; ++d)
        {
            for (int dir = 0; dir < 2 && !ok; ++dir)
            {
                if (dir == 1 && d == 0)
                    continue;
                const int32_t age = dir == 0 ? static_cast<int32_t>(minutes_ago) + d
                                             : static_cast<int32_t>(minutes_ago) - d;
                if (age < 0 || age >= count)
                    continue;
                const int16_t v = extract(at_age(static_cast<uint16_t>(age)), field);
                if (v != METEO_SNAPSHOT_INVALID)
                {
                    value = v;
                    ok = true;
                }
            }
        }
        unlock();
        return ok;
    }

    bool meteo_snapshot_minmax(const int16_t *data, uint16_t n, int16_t &lo, int16_t &hi)
    {
        bool have = false;
        for (uint16_t i = 0; i < n; ++i)
        {
            const int16_t v = data[i];
            if (v == METEO_SNAPSHOT_INVALID)
                continue;
            if (!have || v < lo)
                lo = v;
            if (!have || v > hi)
                hi = v;
            have = true;
        }
        return have;
    }
}
