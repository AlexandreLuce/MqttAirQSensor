#pragma once

#include <Arduino.h>

// Built-in RGB LED (WS2812) of the ESP32-S3 board.
#ifndef LED_PIN
#define LED_PIN 48
#endif

enum class LedMode
{
    Solid,
    Blink,     // 1 s on / 1 s off
    BlinkFast, // 200 ms on / 200 ms off
    Pulse      // breathing
};

struct LedState
{
    uint32_t rgb;      // 0xRRGGBB target colour, full scale (brightness is applied separately)
    LedMode mode;
    const char *code;  // identifier used by the web interface legend
    const char *label; // human readable meaning
};

void ledBegin();
void ledUpdate();   // call from loop()
void ledFlash();    // short white flash (MQTT publication)
LedState ledState();
const char *ledModeName(LedMode mode);
uint32_t ledOutputColor(); // 0xRRGGBB value currently sent to the LED (after brightness, fade and blink)

// Continuous air quality score from 1.0 (excellent) to 5.0 (unhealthy), computed
// from eCO2 and TVOC (the worst of both). Returns 0 when no measurement is available.
float airQualityScore();
