#include "solar_times.h"

#include <math.h>

namespace svmale
{
    namespace
    {
        constexpr double RAD = 3.14159265358979323846 / 180.0;
        constexpr double ZENITH = 90.833;
        constexpr int64_t DAY_MS = 86400000;

        void solar_parameters(double julian_day, double &equation_minutes, double &declination)
        {
            const double t = (julian_day - 2451545.0) / 36525.0;
            double longitude = fmod(280.46646 + t * (36000.76983 + t * 0.0003032), 360.0);
            if (longitude < 0.0)
                longitude += 360.0;
            const double anomaly = (357.52911 + t * (35999.05029 - 0.0001537 * t)) * RAD;
            const double eccentricity = 0.016708634 - t * (0.000042037 + 0.0000001267 * t);
            const double center = sin(anomaly) * (1.914602 - t * (0.004817 + 0.000014 * t)) +
                                  sin(2.0 * anomaly) * (0.019993 - 0.000101 * t) +
                                  sin(3.0 * anomaly) * 0.000289;
            const double omega = (125.04 - 1934.136 * t) * RAD;
            const double apparent = (longitude + center - 0.00569 - 0.00478 * sin(omega)) * RAD;
            const double obliquity = (23.0 + (26.0 + (21.448 - t * (46.815 + t * (0.00059 -
                                         t * 0.001813))) / 60.0) / 60.0 + 0.00256 * cos(omega)) * RAD;
            declination = asin(sin(obliquity) * sin(apparent));
            const double y = tan(obliquity / 2.0) * tan(obliquity / 2.0);
            const double l = longitude * RAD;
            equation_minutes = 4.0 / RAD *
                (y * sin(2.0 * l) - 2.0 * eccentricity * sin(anomaly) +
                 4.0 * eccentricity * y * sin(anomaly) * cos(2.0 * l) -
                 0.5 * y * y * sin(4.0 * l) - 1.25 * eccentricity * eccentricity * sin(2.0 * anomaly));
        }

        bool hour_angle(double latitude, double declination, double &angle)
        {
            const double denominator = cos(latitude) * cos(declination);
            if (fabs(denominator) < 1e-12)
                return false;
            const double cosine = (cos(ZENITH * RAD) - sin(latitude) * sin(declination)) / denominator;
            if (cosine < -1.0 || cosine > 1.0)
                return false;
            angle = acos(cosine) / RAD;
            return true;
        }

        bool event_minutes(double julian_day, double latitude, double longitude, double noon,
                           bool sunrise, double &minutes)
        {
            minutes = noon;
            for (int i = 0; i < 3; ++i)
            {
                double equation, declination, angle;
                solar_parameters(julian_day + minutes / 1440.0, equation, declination);
                if (!hour_angle(latitude, declination, angle))
                    return false;
                minutes = 720.0 - 4.0 * longitude - equation + (sunrise ? -4.0 : 4.0) * angle;
            }
            return isfinite(minutes);
        }
    }

    SolarTimes calculate_solar_times(uint64_t utc_timestamp_ms, double latitude_degrees,
                                    double longitude_degrees)
    {
        SolarTimes result;
        if (utc_timestamp_ms > 253402300799999ULL ||
            !isfinite(latitude_degrees) || !isfinite(longitude_degrees) ||
            latitude_degrees < -90.0 || latitude_degrees > 90.0 ||
            longitude_degrees < -180.0 || longitude_degrees > 180.0)
            return result;

        const int64_t midnight = static_cast<int64_t>(utc_timestamp_ms / DAY_MS) * DAY_MS;
        const double julian_day = 2440587.5 + static_cast<double>(midnight / DAY_MS);
        const double latitude = latitude_degrees * RAD;
        double noon = 720.0 - 4.0 * longitude_degrees;
        double equation, declination;
        for (int i = 0; i < 3; ++i)
        {
            solar_parameters(julian_day + noon / 1440.0, equation, declination);
            noon = 720.0 - 4.0 * longitude_degrees - equation;
        }
        solar_parameters(julian_day + noon / 1440.0, equation, declination);
        const double center = sin(latitude) * sin(declination);
        const double amplitude = cos(latitude) * cos(declination);
        const double horizon = cos(ZENITH * RAD);
        if (center - amplitude > horizon || center + amplitude < horizon)
        {
            result.valid = true;
            result.polar_day = center - amplitude > horizon;
            result.polar_night = !result.polar_day;
            return result;
        }

        double rise, set;
        if (!event_minutes(julian_day, latitude, longitude_degrees, noon, true, rise) ||
            !event_minutes(julian_day, latitude, longitude_degrees, noon, false, set) || rise >= set)
            return result;
        result.sunrise_utc_ms = midnight + static_cast<int64_t>(llround(rise * 60000.0));
        result.sunset_utc_ms = midnight + static_cast<int64_t>(llround(set * 60000.0));
        result.valid = true;
        return result;
    }
}
