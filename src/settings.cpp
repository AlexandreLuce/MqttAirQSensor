#include "settings.h"

#include <Preferences.h>

Settings settings;

static const char *NVS_NAMESPACE = "mqttairq";

void settingsLoad()
{
    Preferences p;
    p.begin(NVS_NAMESPACE, true);

    settings.wifiSsid = p.getString("wifi_ssid", DEFAULT_WIFI_SSID);
    settings.wifiPass = p.getString("wifi_pass", DEFAULT_WIFI_PASSWORD);

    settings.mqttHost = p.getString("mqtt_host", DEFAULT_MQTT_HOST);
    settings.mqttPort = p.getUShort("mqtt_port", DEFAULT_MQTT_PORT);
    settings.mqttUser = p.getString("mqtt_user", DEFAULT_MQTT_USER);
    settings.mqttPass = p.getString("mqtt_pass", DEFAULT_MQTT_PASSWORD);
    settings.mqttTopic = p.getString("mqtt_topic", "");
    settings.publishInterval = p.getUShort("pub_interval", 30);

    settings.ledBrightness = p.getUChar("led_bright", 20);

    p.end();

    if (settings.publishInterval < 5)
        settings.publishInterval = 5;
}

void settingsSaveWifi()
{
    Preferences p;
    p.begin(NVS_NAMESPACE, false);
    p.putString("wifi_ssid", settings.wifiSsid);
    p.putString("wifi_pass", settings.wifiPass);
    p.end();
}

void settingsSaveMqtt()
{
    Preferences p;
    p.begin(NVS_NAMESPACE, false);
    p.putString("mqtt_host", settings.mqttHost);
    p.putUShort("mqtt_port", settings.mqttPort);
    p.putString("mqtt_user", settings.mqttUser);
    p.putString("mqtt_pass", settings.mqttPass);
    p.putString("mqtt_topic", settings.mqttTopic);
    p.putUShort("pub_interval", settings.publishInterval);
    p.end();
}

void settingsSaveDevice()
{
    Preferences p;
    p.begin(NVS_NAMESPACE, false);
    p.putUChar("led_bright", settings.ledBrightness);
    p.end();
}

void settingsFactoryReset()
{
    Preferences p;
    p.begin(NVS_NAMESPACE, false);
    p.clear();
    p.end();
}
