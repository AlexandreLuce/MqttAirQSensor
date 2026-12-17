// ---------------------------------------------------------------------------
// MqttAirQSensor
// ENS160 (eCO2, TVOC, AQI) + AHT21 (temperature, humidity) on ESP32-S3.
// Publishes the readings to an MQTT broker and serves a web interface for
// the live values and the Wi-Fi / MQTT settings (with a fallback access point).
// ---------------------------------------------------------------------------

#include <Arduino.h>
#include <Wire.h>
#include <WiFi.h>
#include <ArduinoJson.h>
#include <time.h>
#include <ScioSense_ENS16x.h>
#include "Custom_AHT21.h"

#include "app_state.h"
#include "led.h"
#include "network.h"
#include "ota.h"
#include "settings.h"
#include "web_server.h"

// I2C configuration
#define SDA_PIN 4
#define SCL_PIN 5
#define ENS160_I2C_ADDRESS 0x53

static const unsigned long SENSOR_PERIOD_MS = 2000;       // ENS160 produces a value every second
static const unsigned long SENSOR_RETRY_MS = 10000;       // re-initialisation of a missing sensor
static const uint8_t ENS160_MAX_ERRORS = 5;               // consecutive errors before re-initialisation

AppState app;

static CustomAHT21 aht21;
static ENS160 ens160;

static unsigned long lastSensorRead = 0;
static unsigned long lastSensorRetry = 0;
static uint8_t ensErrors = 0;

/**
 * @brief Transforms the current UTC time into format "%Y-%m-%dT%H:%M:%SZ"
 */
static String getFormattedTime()
{
    const time_t now = time(nullptr);
    struct tm timeInfo;
    gmtime_r(&now, &timeInfo);

    char buffer[25];
    strftime(buffer, sizeof(buffer), "%Y-%m-%dT%H:%M:%SZ", &timeInfo);
    return String(buffer);
}

static bool initAht21()
{
    app.ahtOk = aht21.begin(&Wire);
    LOGF("[sensors] AHT21 %s\n", app.ahtOk ? "OK" : "not found");
    return app.ahtOk;
}

static bool initEns160()
{
    ens160.begin(&Wire, ENS160_I2C_ADDRESS);
    app.ensOk = ens160.init() && ens160.startStandardMeasure() == RESULT_OK;
    ensErrors = 0;
    LOGF("[sensors] ENS160 %s\n", app.ensOk ? "OK" : "not found");
    return app.ensOk;
}

static void readSensors()
{
    // Temperature / humidity, also used to compensate the ENS160.
    if (app.ahtOk)
    {
        const AHT21Data d = aht21.read();
        if (d.ok)
        {
            app.temperature = d.temp;
            app.humidity = d.humidity;
            if (app.ensOk)
                ens160.writeCompensation(Ens16x_CalcTempInFromCelsius(d.temp), Ens16x_CalcRhIn(d.humidity));
        }
        else
        {
            app.ahtOk = false;
        }
    }

    if (app.ensOk)
    {
        if (ens160.update() == RESULT_OK)
        {
            ensErrors = 0;
            if (ens160.hasNewData())
            {
                app.eco2 = ens160.getEco2();
                app.tvoc = ens160.getTvoc();
                app.aqi = ens160.getAirQualityIndex_UBA();
                app.validity = (ens160.getDeviceStatus() >> 2) & 0x03;
                app.hasData = true;
                app.lastReadMs = millis();

                LOGF("[sensors] T=%.1f H=%.1f eCO2=%u TVOC=%u AQI=%u validity=%u\n", app.temperature,
                     app.humidity, app.eco2, app.tvoc, app.aqi, app.validity);
            }
        }
        else if (++ensErrors >= ENS160_MAX_ERRORS)
        {
            app.ensOk = false;
        }
    }
}

static void publishReadings()
{
    JsonDocument json;
    json["timestamp"] = getFormattedTime();
    json["eco2"] = app.eco2;
    json["tvoc"] = app.tvoc;
    json["aqi"] = app.aqi;
    json["humidity"] = roundf(app.humidity * 100.0f) / 100.0f;
    json["temperature"] = roundf(app.temperature * 100.0f) / 100.0f;
    json["rssi"] = WiFi.RSSI();
    json["validity"] = app.validity;

    char buffer[256];
    serializeJson(json, buffer, sizeof(buffer));

    if (netMqttPublish(buffer))
    {
        app.lastPublishMs = millis();
        app.publishCount++;
        ledFlash();
        LOGF("[MQTT] Published to %s: %s\n", netMqttTopic().c_str(), buffer);
    }
}

void setup()
{
    Serial.begin(115200);
    LOGF("\n%s %s starting...\n", PROJECT_NAME, FW_VERSION);

#ifdef SIMULATE_BOOT_CRASH
    // Test build only: crashes at boot to check that the OTA rollback restores
    // the previous firmware (see docs/architecture.md).
    delay(500);
    abort();
#endif

    ledBegin();
    settingsLoad();

    Wire.begin(SDA_PIN, SCL_PIN);
    initAht21();
    initEns160();

    netBegin();
    webBegin();

    LOGF("Setup complete.\n");
}

void loop()
{
    const unsigned long now = millis();

    netLoop();
    webLoop();
    otaLoop();

    // Retry the initialisation of a missing sensor.
    if ((!app.ahtOk || !app.ensOk) && now - lastSensorRetry > SENSOR_RETRY_MS)
    {
        lastSensorRetry = now;
        if (!app.ahtOk)
            initAht21();
        if (!app.ensOk)
            initEns160();
    }

    if (now - lastSensorRead >= SENSOR_PERIOD_MS)
    {
        lastSensorRead = now;
        readSensors();
    }

    // Publish the first reading as soon as possible, then every interval.
    if (app.hasData && netMqttConnected() &&
        (app.lastPublishMs == 0 || now - app.lastPublishMs >= settings.publishInterval * 1000UL))
    {
        publishReadings();
    }

    ledUpdate();
    delay(2);
}
