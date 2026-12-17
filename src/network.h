#pragma once

#include <Arduino.h>

// Wi-Fi (station + fallback access point with captive portal) and MQTT.

void netBegin();
void netLoop();

// Wi-Fi
bool netStaConnected();
bool netStaConnecting();
bool netApActive();
String netApSsid();
String netHostname();
String netDeviceId();   // MAC address without ':' (e.g. "A1B2C3D4E5F6")

// MQTT
void netMqttApplySettings(); // call after the MQTT settings changed
bool netMqttEnabled();
bool netMqttConnected();
int netMqttState();          // PubSubClient state code
const char *netMqttStateText();
String netMqttTopic();
String netMqttDefaultTopic();
bool netMqttPublish(const char *payload);
