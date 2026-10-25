#pragma once

#include <stdint.h>

namespace svmale
{
    struct SolarTimes
    {
        bool valid = false;
        bool polar_day = false;
        bool polar_night = false;
        // Absolute UTC timestamps; usable only for a valid, non-polar result.
        int64_t sunrise_utc_ms = 0;
        int64_t sunset_utc_ms = 0;
    };

    // Uses the UTC calendar date of the timestamp (Unix milliseconds, 1970..9999).
    // Events for that solar day may fall on an adjacent UTC calendar date.
    SolarTimes calculate_solar_times(uint64_t utc_timestamp_ms, double latitude_degrees,
                                    double longitude_degrees);
}
