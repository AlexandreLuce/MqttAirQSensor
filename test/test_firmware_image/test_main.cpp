// Unit tests of the OTA firmware checks (lib/FirmwareImage).
// Run on the board: pio test -e test -f test_firmware_image

#include <Arduino.h>
#include <unity.h>
#include <string.h>
#include <FirmwareImage.h>

using namespace FirmwareImage;

static const uint16_t ESP32S3 = 0x0009;

#define ASSERT_CHECK(expected, actual) TEST_ASSERT_EQUAL_INT((int)(expected), (int)(actual))

// Minimal valid application header for an ESP32-S3.
static void makeAppHeader(uint8_t *buf, size_t len)
{
    memset(buf, 0, len);
    buf[0] = 0xE9;         // image magic
    buf[1] = 5;            // segment count
    buf[12] = 0x09;        // chip id (LE)
    buf[13] = 0x00;
    buf[0x20] = 0x32;      // esp_app_desc_t magic 0xABCD5432 (LE)
    buf[0x21] = 0x54;
    buf[0x22] = 0xCD;
    buf[0x23] = 0xAB;
}

void setUp() {}
void tearDown() {}

void test_header_valid()
{
    uint8_t h[64];
    makeAppHeader(h, sizeof(h));
    ASSERT_CHECK(HeaderCheck::Ok, checkHeader(h, sizeof(h), ESP32S3));
}

void test_header_too_short()
{
    uint8_t h[64];
    makeAppHeader(h, sizeof(h));
    ASSERT_CHECK(HeaderCheck::TooShort, checkHeader(h, HEADER_SIZE - 1, ESP32S3));
    ASSERT_CHECK(HeaderCheck::TooShort, checkHeader(nullptr, 100, ESP32S3));
}

void test_header_not_esp_image()
{
    uint8_t h[64];
    makeAppHeader(h, sizeof(h));
    h[0] = 'P'; // e.g. a PNG or a text file
    ASSERT_CHECK(HeaderCheck::NotEspImage, checkHeader(h, sizeof(h), ESP32S3));
}

void test_header_wrong_chip()
{
    uint8_t h[64];
    makeAppHeader(h, sizeof(h));
    h[12] = 0x00; // ESP32
    ASSERT_CHECK(HeaderCheck::WrongChip, checkHeader(h, sizeof(h), ESP32S3));
    h[12] = 0x05; // ESP32-C3
    ASSERT_CHECK(HeaderCheck::WrongChip, checkHeader(h, sizeof(h), ESP32S3));
}

void test_header_bootloader_or_factory_rejected()
{
    uint8_t h[64];
    makeAppHeader(h, sizeof(h));
    h[0x20] = 0x00; // bootloader / factory image: no application descriptor
    ASSERT_CHECK(HeaderCheck::NotAnApp, checkHeader(h, sizeof(h), ESP32S3));
}

void test_describe_messages()
{
    TEST_ASSERT_NOT_NULL(strstr(describe(HeaderCheck::NotAnApp), "firmware.bin"));
    TEST_ASSERT_NOT_NULL(strstr(describe(HeaderCheck::WrongChip), "ESP32-S3"));
}

void test_marker_in_single_chunk()
{
    MarkerScanner s("MqttAirQSensor");
    const char data[] = "....xx MqttAirQSensor yy....";
    s.feed((const uint8_t *)data, strlen(data));
    TEST_ASSERT_TRUE(s.found());
}

void test_marker_absent()
{
    MarkerScanner s("MqttAirQSensor");
    const char data[] = "MqttAirQ Sensor, MqttAirQSenso, mqttairqsensor";
    s.feed((const uint8_t *)data, strlen(data));
    TEST_ASSERT_FALSE(s.found());
}

void test_marker_split_at_every_position()
{
    const char text[] = "0123456789MqttAirQSensor0123456789";
    const size_t len = strlen(text);
    for (size_t cut = 1; cut < len; cut++)
    {
        MarkerScanner s("MqttAirQSensor");
        s.feed((const uint8_t *)text, cut);
        s.feed((const uint8_t *)text + cut, len - cut);
        TEST_ASSERT_TRUE_MESSAGE(s.found(), "marker split across two chunks not found");
    }
}

void test_marker_byte_by_byte()
{
    const char text[] = "abcMqttAirQSensordef";
    MarkerScanner s("MqttAirQSensor");
    for (size_t i = 0; i < strlen(text); i++)
        s.feed((const uint8_t *)text + i, 1);
    TEST_ASSERT_TRUE(s.found());
}

void test_marker_reset()
{
    MarkerScanner s("MqttAirQSensor");
    s.feed((const uint8_t *)"MqttAirQSensor", 14);
    TEST_ASSERT_TRUE(s.found());
    s.reset();
    TEST_ASSERT_FALSE(s.found());
    s.feed((const uint8_t *)"MqttAirQ", 8); // partial marker must not leak from before reset
    TEST_ASSERT_FALSE(s.found());
}

void setup()
{
    delay(2000); // let the USB serial port connect

    UNITY_BEGIN();
    RUN_TEST(test_header_valid);
    RUN_TEST(test_header_too_short);
    RUN_TEST(test_header_not_esp_image);
    RUN_TEST(test_header_wrong_chip);
    RUN_TEST(test_header_bootloader_or_factory_rejected);
    RUN_TEST(test_describe_messages);
    RUN_TEST(test_marker_in_single_chunk);
    RUN_TEST(test_marker_absent);
    RUN_TEST(test_marker_split_at_every_position);
    RUN_TEST(test_marker_byte_by_byte);
    RUN_TEST(test_marker_reset);
    UNITY_END();
}

void loop() {}
