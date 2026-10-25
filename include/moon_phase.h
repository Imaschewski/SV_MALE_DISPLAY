#pragma once

#include <stdint.h>

namespace svmale
{
    enum class MoonPhaseKind
    {
        NewMoon,
        WaxingCrescent,
        FirstQuarter,
        WaxingGibbous,
        FullMoon,
        WaningGibbous,
        LastQuarter,
        WaningCrescent
    };

    struct MoonPhase
    {
        bool valid = false;
        double age_days = 0.0;
        double illumination_percent = 0.0;
        bool waxing = false;
        MoonPhaseKind phase = MoonPhaseKind::NewMoon;
    };

    // Meeus lunar arguments / periodic terms and true-new-moon correction.
    // Low-precision astronomical result, not an ephemeris for navigation.
    // Supported UTC dates: 1970 through 2100; timestamps are Unix milliseconds.
    MoonPhase calculate_moon_phase(uint64_t utc_timestamp_ms);
}
