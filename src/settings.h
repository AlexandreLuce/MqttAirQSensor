#pragma once

#include <Arduino.h>

// ---------------------------------------------------------------------------
// MqttAirQSensor - persistent settings (stored in NVS through Preferences)
// ---------------------------------------------------------------------------

#define PROJECT_NAME "MqttAirQSensor"
#ifndef FW_VERSION
#define FW_VERSION "2.1.0"
#endif

// Optional compile-time defaults, used only when nothing is stored in NVS yet.
// Set them from platformio.ini (build_flags) rather than in the source code, e.g.
//   -D DEFAULT_WIFI_SSID=\"MyWifi\"
#ifndef DEFAULT_WIFI_SSID
#define DEFAULT_WIFI_SSID ""
#endif
#ifndef DEFAULT_WIFI_PASSWORD
#define DEFAULT_WIFI_PASSWORD ""
#endif
#ifndef DEFAULT_MQTT_HOST
#define DEFAULT_MQTT_HOST ""
#endif
#ifndef DEFAULT_MQTT_PORT
#define DEFAULT_MQTT_PORT 1883
#endif
#ifndef DEFAULT_MQTT_USER
#define DEFAULT_MQTT_USER ""
#endif
#ifndef DEFAULT_MQTT_PASSWORD
#define DEFAULT_MQTT_PASSWORD ""
#endif

// Password of the fallback access point (WPA2, at least 8 characters).
#ifndef AP_PASSWORD
#define AP_PASSWORD "airquality"
#endif

struct Settings
{
    // Wi-Fi station
    String wifiSsid;
    String wifiPass;

    // MQTT
    String mqttHost;           // IP or hostname; empty = MQTT disabled
    uint16_t mqttPort = 1883;
    String mqttUser;
    String mqttPass;
    String mqttTopic;          // empty = default topic "sensors/<MAC>"
    uint16_t publishInterval = 30; // seconds

    // Device
    uint8_t ledBrightness = 20; // 0 (off) .. 255
};

extern Settings settings;

void settingsLoad();
void settingsSaveWifi();
void settingsSaveMqtt();
void settingsSaveDevice();
void settingsFactoryReset();
