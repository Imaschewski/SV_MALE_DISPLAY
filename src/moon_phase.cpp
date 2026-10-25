#include "moon_phase.h"

#include <math.h>

namespace svmale
{
    namespace
    {
        constexpr double RAD = 3.14159265358979323846 / 180.0;
        constexpr double SYNODIC_MONTH = 29.530588853;

        double normalized(double angle)
        {
            angle = fmod(angle, 360.0);
            return angle < 0.0 ? angle + 360.0 : angle;
        }

        double sine(double angle)
        {
            return sin(normalized(angle) * RAD);
        }

        double true_new_moon(double k)
        {
            const double t = k / 1236.85;
            const double t2 = t * t, t3 = t2 * t, t4 = t3 * t;
            const double e = 1.0 - 0.002516 * t - 0.0000074 * t2;
            const double m = 2.5534 + 29.10535670 * k - 0.0000014 * t2 - 0.00000011 * t3;
            const double p = 201.5643 + 385.81693528 * k + 0.0107582 * t2 + 0.00001238 * t3 - 0.000000058 * t4;
            const double f = 160.7108 + 390.67050284 * k - 0.0016118 * t2 - 0.00000227 * t3 + 0.000000011 * t4;
            const double omega = 124.7746 - 1.56375580 * k + 0.0020672 * t2 + 0.00000215 * t3;
            const double correction =
                -0.40720 * sine(p) + 0.17241 * e * sine(m) + 0.01608 * sine(2 * p) +
                0.01039 * sine(2 * f) + 0.00739 * e * sine(p - m) -
                0.00514 * e * sine(p + m) + 0.00208 * e * e * sine(2 * m) -
                0.00111 * sine(p - 2 * f) - 0.00057 * sine(p + 2 * f) +
                0.00056 * e * sine(2 * p + m) - 0.00042 * sine(3 * p) +
                0.00042 * e * sine(m + 2 * f) + 0.00038 * e * sine(m - 2 * f) -
                0.00024 * e * sine(2 * p - m) - 0.00017 * sine(omega) -
                0.00007 * sine(p + 2 * m) + 0.00004 * sine(2 * p - 2 * f) +
                0.00004 * sine(3 * m) + 0.00003 * sine(p + m - 2 * f) +
                0.00003 * sine(2 * p + 2 * f) - 0.00003 * sine(p + m + 2 * f) +
                0.00003 * sine(p - m + 2 * f) - 0.00002 * sine(p - m - 2 * f) -
                0.00002 * sine(3 * p + m) + 0.00002 * sine(4 * p);
            return 2451550.09765 + SYNODIC_MONTH * k + 0.0001337 * t2 -
                   0.000000150 * t3 + 0.00000000073 * t4 + correction +
                   0.000325 * sine(299.77 + 0.107408 * k - 0.009173 * t2);
        }
    }

    MoonPhase calculate_moon_phase(uint64_t utc_timestamp_ms)
    {
        MoonPhase result;
        if (utc_timestamp_ms > 4133980799999ULL)
            return result;
        const double jd_utc = 2440587.5 + utc_timestamp_ms / 86400000.0;
        // Approximate TT-UTC suffices for this low-precision phase display.
        const double year = 2000.0 + (jd_utc - 2451545.0) / 365.2425;
        const double u = (year - 1820.0) / 100.0;
        const double jd = jd_utc + (-20.0 + 32.0 * u * u) / 86400.0;
        const double t = (jd - 2451545.0) / 36525.0;
        const double t2 = t * t, t3 = t2 * t, t4 = t3 * t;
        const double d = normalized(297.8501921 + 445267.1114034 * t - 0.0018819 * t2 +
                                    t3 / 545868.0 - t4 / 113065000.0);
        const double m = normalized(357.5291092 + 35999.0502909 * t - 0.0001536 * t2 +
                                    t3 / 24490000.0);
        const double p = normalized(134.9633964 + 477198.8675055 * t + 0.0087414 * t2 +
                                    t3 / 69699.0 - t4 / 14712000.0);
        const double f = normalized(93.2720950 + 483202.0175233 * t - 0.0036539 * t2 -
                                    t3 / 3526000.0 + t4 / 863310000.0);
        const double l = normalized(218.3164477 + 481267.88123421 * t - 0.0015786 * t2 +
                                    t3 / 538841.0 - t4 / 65194000.0);
        const double e = 1.0 - 0.002516 * t - 0.0000074 * t2;
        const double lunar_longitude = l +
            6.288774 * sine(p) + 1.274027 * sine(2 * d - p) + 0.658314 * sine(2 * d) +
            0.213618 * sine(2 * p) - 0.185116 * e * sine(m) - 0.114332 * sine(2 * f) +
            0.058793 * sine(2 * d - 2 * p) + 0.057066 * e * sine(2 * d - m - p) +
            0.053322 * sine(2 * d + p) + 0.045758 * e * sine(2 * d - m) -
            0.040923 * e * sine(m - p) - 0.034720 * sine(d) -
            0.030383 * e * sine(m + p) + 0.015327 * sine(2 * d - 2 * f) -
            0.012528 * sine(p + 2 * f) + 0.010980 * sine(p - 2 * f) +
            0.010675 * sine(4 * d - p) + 0.010034 * sine(3 * p) +
            0.008548 * sine(4 * d - 2 * p) - 0.007888 * e * sine(2 * d + m - p);
        const double latitude = 5.128122 * sine(f) + 0.280602 * sine(p + f) +
            0.277693 * sine(p - f) + 0.173237 * sine(2 * d - f) +
            0.055413 * sine(2 * d - p + f) + 0.046271 * sine(2 * d - p - f) +
            0.032573 * sine(2 * d + f) + 0.017198 * sine(2 * p + f);
        const double solar_anomaly = normalized(357.52911 + t * (35999.05029 - 0.0001537 * t));
        const double solar_longitude = normalized(280.46646 + t * (36000.76983 + 0.0003032 * t)) +
            (1.914602 - t * (0.004817 + 0.000014 * t)) * sine(solar_anomaly) +
            (0.019993 - 0.000101 * t) * sine(2 * solar_anomaly) + 0.000289 * sine(3 * solar_anomaly);
        const double elongation = normalized(lunar_longitude - solar_longitude);
        double cosine = cos(latitude * RAD) * cos(elongation * RAD);
        cosine = fmax(-1.0, fmin(1.0, cosine));
        const double separation = acos(cosine);
        const double distance = 385000.56 - 20905.355 * cos(p * RAD) -
            3699.111 * cos((2 * d - p) * RAD) - 2955.968 * cos(2 * d * RAD);
        const double phase_angle = atan2(149597870.7 * sin(separation),
                                         distance - 149597870.7 * cosine);

        double k = floor((jd - 2451550.09765) / SYNODIC_MONTH);
        if (true_new_moon(k) > jd)
            k -= 1.0;
        else if (true_new_moon(k + 1.0) <= jd)
            k += 1.0;
        result.age_days = jd - true_new_moon(k);
        result.illumination_percent = 50.0 * (1.0 + cos(phase_angle));
        result.waxing = elongation < 180.0;
        result.phase = static_cast<MoonPhaseKind>(static_cast<int>(floor((elongation + 22.5) / 45.0)) % 8);
        result.valid = isfinite(result.age_days) && result.age_days >= 0.0 && result.age_days < 30.0 &&
                       isfinite(result.illumination_percent);
        return result;
    }
}
