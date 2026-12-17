// Unit tests of the air quality score and LED gradient (lib/AirQuality).
// Run on the board: pio test -f test_air_quality

#include <Arduino.h>
#include <unity.h>
#include <math.h>
#include <AirQuality.h>

using namespace AirQuality;

static const float TOLERANCE = 0.001f;

static uint8_t R(uint32_t c) { return (c >> 16) & 0xFF; }
static uint8_t G(uint32_t c) { return (c >> 8) & 0xFF; }
static uint8_t B(uint32_t c) { return c & 0xFF; }

void setUp() {}
void tearDown() {}

void test_eco2_breakpoints()
{
    TEST_ASSERT_FLOAT_WITHIN(TOLERANCE, 1.0f, eco2Score(0));
    TEST_ASSERT_FLOAT_WITHIN(TOLERANCE, 1.0f, eco2Score(400));
    TEST_ASSERT_FLOAT_WITHIN(TOLERANCE, 2.0f, eco2Score(600));
    TEST_ASSERT_FLOAT_WITHIN(TOLERANCE, 3.0f, eco2Score(800));
    TEST_ASSERT_FLOAT_WITHIN(TOLERANCE, 4.0f, eco2Score(1000));
    TEST_ASSERT_FLOAT_WITHIN(TOLERANCE, 5.0f, eco2Score(1500));
    TEST_ASSERT_FLOAT_WITHIN(TOLERANCE, 5.0f, eco2Score(65000));
}

void test_eco2_interpolation()
{
    TEST_ASSERT_FLOAT_WITHIN(TOLERANCE, 1.5f, eco2Score(500));
    TEST_ASSERT_FLOAT_WITHIN(TOLERANCE, 4.5f, eco2Score(1250));
}

void test_tvoc_breakpoints()
{
    TEST_ASSERT_FLOAT_WITHIN(TOLERANCE, 1.0f, tvocScore(0));
    TEST_ASSERT_FLOAT_WITHIN(TOLERANCE, 2.0f, tvocScore(65));
    TEST_ASSERT_FLOAT_WITHIN(TOLERANCE, 3.0f, tvocScore(220));
    TEST_ASSERT_FLOAT_WITHIN(TOLERANCE, 4.0f, tvocScore(660));
    TEST_ASSERT_FLOAT_WITHIN(TOLERANCE, 5.0f, tvocScore(2200));
    TEST_ASSERT_FLOAT_WITHIN(TOLERANCE, 5.0f, tvocScore(60000));
}

void test_score_takes_worst_metric()
{
    TEST_ASSERT_FLOAT_WITHIN(TOLERANCE, 4.0f, score(400, 660));  // TVOC worst
    TEST_ASSERT_FLOAT_WITHIN(TOLERANCE, 3.0f, score(800, 0));    // eCO2 worst
    TEST_ASSERT_FLOAT_WITHIN(TOLERANCE, 1.0f, score(400, 0));
}

void test_score_is_monotonic()
{
    float previous = 0;
    for (int eco2 = 300; eco2 <= 2000; eco2 += 10)
    {
        const float s = score(eco2, 0);
        TEST_ASSERT_TRUE(s >= previous);
        TEST_ASSERT_TRUE(s >= 1.0f && s <= 5.0f);
        previous = s;
    }
}

void test_score_handles_nan()
{
    TEST_ASSERT_FLOAT_WITHIN(TOLERANCE, 1.0f, score(NAN, NAN));
    TEST_ASSERT_FLOAT_WITHIN(TOLERANCE, 3.0f, score(NAN, 220));
}

void test_level_rounding()
{
    TEST_ASSERT_EQUAL_INT(1, level(0.0f));
    TEST_ASSERT_EQUAL_INT(1, level(1.49f));
    TEST_ASSERT_EQUAL_INT(2, level(1.5f));
    TEST_ASSERT_EQUAL_INT(3, level(3.2f));
    TEST_ASSERT_EQUAL_INT(5, level(4.6f));
    TEST_ASSERT_EQUAL_INT(5, level(9.0f));
}

void test_gradient_stops()
{
    TEST_ASSERT_EQUAL_HEX32(0x00FF00, gradientColor(1.0f));
    TEST_ASSERT_EQUAL_HEX32(0x5AFF00, gradientColor(2.0f));
    TEST_ASSERT_EQUAL_HEX32(0xFF9600, gradientColor(3.0f));
    TEST_ASSERT_EQUAL_HEX32(0xFF3200, gradientColor(4.0f));
    TEST_ASSERT_EQUAL_HEX32(0xFF0000, gradientColor(5.0f));
}

void test_gradient_clamps_out_of_range()
{
    TEST_ASSERT_EQUAL_HEX32(0x00FF00, gradientColor(0.0f));
    TEST_ASSERT_EQUAL_HEX32(0xFF0000, gradientColor(12.0f));
    TEST_ASSERT_EQUAL_HEX32(0x00FF00, gradientColor(NAN));
}

void test_gradient_is_continuous()
{
    // From green to red: red never decreases, green never increases, no blue.
    uint32_t prev = gradientColor(1.0f);
    for (float s = 1.0f; s <= 5.0f; s += 0.05f)
    {
        const uint32_t c = gradientColor(s);
        TEST_ASSERT_TRUE(R(c) >= R(prev));
        TEST_ASSERT_TRUE(G(c) <= G(prev));
        TEST_ASSERT_EQUAL_UINT8(0, B(c));
        TEST_ASSERT_TRUE(abs((int)R(c) - (int)R(prev)) <= 20); // no jump
        TEST_ASSERT_TRUE(abs((int)G(c) - (int)G(prev)) <= 20);
        prev = c;
    }
}

void setup()
{
    delay(2000); // let the USB serial port connect

    UNITY_BEGIN();
    RUN_TEST(test_eco2_breakpoints);
    RUN_TEST(test_eco2_interpolation);
    RUN_TEST(test_tvoc_breakpoints);
    RUN_TEST(test_score_takes_worst_metric);
    RUN_TEST(test_score_is_monotonic);
    RUN_TEST(test_score_handles_nan);
    RUN_TEST(test_level_rounding);
    RUN_TEST(test_gradient_stops);
    RUN_TEST(test_gradient_clamps_out_of_range);
    RUN_TEST(test_gradient_is_continuous);
    UNITY_END();
}

void loop() {}
