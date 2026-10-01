#include "weather_logic.h"
#include <unity.h>

using namespace svmale;

static void assert_hint(const WeatherTrend &trend, const char *expected)
{
    TEST_ASSERT_EQUAL_STRING(expected, weather_hint(trend));
}

static void test_gale_thresholds()
{
    assert_hint({0, 0, 0, 0, 34, 0, 1010, 20}, "WARNUNG: GALE-STAERKE ERREICHT");
    assert_hint({0, 0, 0, 0, 20, 43, 1010, 20}, "WARNUNG: GALE-STAERKE ERREICHT");
}

static void test_rapid_pressure_fall()
{
    assert_hint({-6, 0, 0, 0, 20, 0, 1010, 20},
                "LUFTDRUCK FAELLT SEHR SCHNELL - SEEWETTER PRUEFEN");
}

static void test_rapid_weather_deterioration()
{
    assert_hint({-4, 0, 5, 0, 20, 0, 1010, 20},
                "RASCHE WETTERVERSCHLECHTERUNG MOEGLICH");
}

static void test_cold_front()
{
    assert_hint({2, -2, 0, 30, 20, 0, 1010, 20},
                "KALTFRONT WAHRSCHEINLICH DURCHGEZOGEN");
}

static void test_approaching_front()
{
    assert_hint({-2, 0, 3, 20, 20, 0, 1010, 20},
                "MUSTER EINER HERANNAHENDEN FRONT");
}

static void test_possible_deterioration()
{
    assert_hint({-2, 0, 3, 0, 20, 0, 1010, 20},
                "WETTERVERSCHLECHTERUNG MOEGLICH");
}

static void test_stable_conditions()
{
    assert_hint({0, 0, 0, 0, 20, 0, 1010, 20}, "WETTERLAGE WEITGEHEND STABIL");
}

static void test_no_clear_pattern()
{
    assert_hint({2, 2, 3, 0, 20, 0, 1010, 20}, "KEIN EINDEUTIGES WETTERMUSTER");
}

int main()
{
    UNITY_BEGIN();
    RUN_TEST(test_gale_thresholds);
    RUN_TEST(test_rapid_pressure_fall);
    RUN_TEST(test_rapid_weather_deterioration);
    RUN_TEST(test_cold_front);
    RUN_TEST(test_approaching_front);
    RUN_TEST(test_possible_deterioration);
    RUN_TEST(test_stable_conditions);
    RUN_TEST(test_no_clear_pattern);
    return UNITY_END();
}