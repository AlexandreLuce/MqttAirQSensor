// Hardware tests: I2C wiring and sensors. Needs the board with the ENS160 + AHT21 module.
// Run on the board: pio test -f test_hardware

#include <Arduino.h>
#include <Wire.h>
#include <unity.h>
#include <ScioSense_ENS16x.h>
#include <Custom_AHT21.h>

#define SDA_PIN 4
#define SCL_PIN 5
#define AHT21_ADDRESS 0x38
#define ENS160_ADDRESS 0x53

static ENS160 ens160;
static CustomAHT21 aht21;

void setUp() {}
void tearDown() {}

static bool i2cPresent(uint8_t address)
{
    Wire.beginTransmission(address);
    return Wire.endTransmission() == 0;
}

void test_i2c_aht21_present() { TEST_ASSERT_TRUE_MESSAGE(i2cPresent(AHT21_ADDRESS), "AHT21 not found at 0x38"); }

void test_i2c_ens160_present() { TEST_ASSERT_TRUE_MESSAGE(i2cPresent(ENS160_ADDRESS), "ENS160 not found at 0x53"); }

void test_aht21_reading_is_plausible()
{
    TEST_ASSERT_TRUE(aht21.begin(&Wire));
    const AHT21Data d = aht21.read();
    TEST_ASSERT_TRUE(d.ok);
    TEST_ASSERT_FLOAT_WITHIN(30.0f, 20.0f, d.temp);       // -10 .. 50 degC
    TEST_ASSERT_TRUE(d.humidity >= 0.0f && d.humidity <= 100.0f);
}

void test_ens160_init_and_measure()
{
    ens160.begin(&Wire, ENS160_ADDRESS);
    TEST_ASSERT_TRUE_MESSAGE(ens160.init(), "ENS160 init failed");
    TEST_ASSERT_EQUAL(RESULT_OK, ens160.startStandardMeasure());

    // compensation in the raw format expected by the sensor
    TEST_ASSERT_EQUAL(RESULT_OK, ens160.writeCompensation(Ens16x_CalcTempInFromCelsius(21.0f), Ens16x_CalcRhIn(45.0f)));

    bool gotData = false;
    for (int i = 0; i < 10 && !gotData; i++)
    {
        delay(1100);
        if (ens160.update() == RESULT_OK && ens160.hasNewData())
            gotData = true;
    }
    TEST_ASSERT_TRUE_MESSAGE(gotData, "no data from ENS160 within 11 s");

    const uint8_t aqi = ens160.getAirQualityIndex_UBA();
    TEST_ASSERT_TRUE(aqi >= 1 && aqi <= 5);
    TEST_ASSERT_TRUE(ens160.getEco2() >= 400);
    TEST_ASSERT_TRUE(ens160.getTvoc() <= 65000);

    char msg[96];
    snprintf(msg, sizeof(msg), "eCO2=%u ppm TVOC=%u ppb AQI=%u validity=%u", ens160.getEco2(), ens160.getTvoc(), aqi,
             (ens160.getDeviceStatus() >> 2) & 3);
    TEST_MESSAGE(msg);
}

void setup()
{
    delay(2000); // let the USB serial port connect
    Wire.begin(SDA_PIN, SCL_PIN);

    UNITY_BEGIN();
    RUN_TEST(test_i2c_aht21_present);
    RUN_TEST(test_i2c_ens160_present);
    RUN_TEST(test_aht21_reading_is_plausible);
    RUN_TEST(test_ens160_init_and_measure);
    UNITY_END();
}

void loop() {}
