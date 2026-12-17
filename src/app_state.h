#pragma once

#include <Arduino.h>

// Debug output on the USB serial port: build with -D DEBUG=1 to enable it.
#ifndef DEBUG
#define DEBUG 0
#endif

#define LOGF(...)                         \
    do                                    \
    {                                     \
        if (DEBUG)                        \
            Serial.printf(__VA_ARGS__);   \
    } while (0)

// Last sensor readings and runtime state shared by the modules.
struct AppState
{
    bool ahtOk = false;
    bool ensOk = false;
    bool hasData = false;      // at least one valid ENS160 reading

    float temperature = NAN;   // degC
    float humidity = NAN;      // %RH
    uint16_t eco2 = 0;         // ppm
    uint16_t tvoc = 0;         // ppb
    uint8_t aqi = 0;           // UBA index 1..5 (0 = unknown)
    uint8_t validity = 3;      // ENS160: 0 normal, 1 warm-up, 2 initial start-up, 3 invalid

    unsigned long lastReadMs = 0;
    unsigned long lastPublishMs = 0;
    uint32_t publishCount = 0;
};

extern AppState app;
