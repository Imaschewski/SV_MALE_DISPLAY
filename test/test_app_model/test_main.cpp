#include "app_types.h"
#include <unity.h>

using namespace svmale;

static ValueMetadata metadata(ValueValidity validity, ValueSource source,
                              uint64_t timestamp_ms, bool has_timestamp)
{
    return ValueMetadata(ValueUnit::Knots, validity, source, timestamp_ms,
                         has_timestamp);
}

static void test_valid_zero_is_readable()
{
    AppValue<float> value(0.0f, metadata(ValueValidity::Valid,
                                         ValueSource::Synthetic, 100, true));
    float result = -1.0f;
    TEST_ASSERT_TRUE(value.try_get(result));
    TEST_ASSERT_EQUAL_FLOAT(0.0f, result);
}

static void test_invalid_zero_is_not_readable()
{
    AppValue<float> value(0.0f, metadata(ValueValidity::Invalid,
                                         ValueSource::UartApplication, 100, true));
    float result = 42.0f;
    TEST_ASSERT_FALSE(value.try_get(result));
    TEST_ASSERT_EQUAL_FLOAT(42.0f, result);
}

static void test_stale_value_is_not_readable()
{
    AppValue<float> value(7.5f, metadata(ValueValidity::Stale,
                                         ValueSource::UartApplication, 100, true));
    float result = 42.0f;
    TEST_ASSERT_FALSE(value.try_get(result));
    TEST_ASSERT_EQUAL_FLOAT(42.0f, result);
}

static void test_source_identifies_synthetic_or_uart_data()
{
    AppValue<float> synthetic(4.0f, metadata(ValueValidity::Valid,
                                             ValueSource::Synthetic, 200, true));
    AppValue<float> real(5.0f, metadata(ValueValidity::Valid,
                                        ValueSource::UartApplication, 300, true));
    TEST_ASSERT_EQUAL(static_cast<int>(ValueSource::Synthetic),
                      static_cast<int>(synthetic.metadata().source));
    TEST_ASSERT_EQUAL(static_cast<int>(ValueSource::UartApplication),
                      static_cast<int>(real.metadata().source));
    TEST_ASSERT_EQUAL(static_cast<int>(ValueUnit::Knots),
                      static_cast<int>(real.metadata().unit));
}

static void test_timestamp_and_age()
{
    AppValue<float> value(4.0f, metadata(ValueValidity::Valid,
                                         ValueSource::Synthetic, 1000, true));
    uint64_t age = 0;
    TEST_ASSERT_TRUE(value.age_ms(1250, age));
    TEST_ASSERT_EQUAL_UINT64(250, age);
}

static void test_missing_timestamp_has_no_age()
{
    AppValue<float> value(4.0f, metadata(ValueValidity::Valid,
                                         ValueSource::Synthetic, 0, false));
    uint64_t age = 99;
    TEST_ASSERT_FALSE(value.age_ms(1250, age));
    TEST_ASSERT_EQUAL_UINT64(99, age);
}

static void test_default_app_model_is_unavailable()
{
    AppModel model;
    float result = 42.0f;
    TEST_ASSERT_FALSE(model.sog_knots.try_get(result));
    TEST_ASSERT_EQUAL_FLOAT(42.0f, result);
}

int main()
{
    UNITY_BEGIN();
    RUN_TEST(test_valid_zero_is_readable);
    RUN_TEST(test_invalid_zero_is_not_readable);
    RUN_TEST(test_stale_value_is_not_readable);
    RUN_TEST(test_source_identifies_synthetic_or_uart_data);
    RUN_TEST(test_timestamp_and_age);
    RUN_TEST(test_missing_timestamp_has_no_age);
    RUN_TEST(test_default_app_model_is_unavailable);
    return UNITY_END();
}