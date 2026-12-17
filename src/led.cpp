#include "led.h"

#include <Adafruit_NeoPixel.h>
#include <AirQuality.h>

#include "app_state.h"
#include "network.h"
#include "ota.h"
#include "settings.h"

static Adafruit_NeoPixel strip(1, LED_PIN, NEO_GRB + NEO_KHZ800);
static uint32_t shownColor = 0xFFFFFFFF;
static unsigned long flashUntil = 0;

// Colour smoothly displayed (fades towards the target colour).
static float curR = 0, curG = 0, curB = 0;
static unsigned long lastUpdateMs = 0;
static const float FADE_TIME_CONSTANT_MS = 600.0f; // ~2 s to reach the new colour

// LED colour code. Keep it in sync with the legend of the web interface (web_page.h).
static const uint32_t COLOR_BOOT = 0xFFFFFF;
static const uint32_t COLOR_WIFI = 0x0000FF;
static const uint32_t COLOR_AP = 0xA000FF;
static const uint32_t COLOR_ERROR = 0xFF0000;
static const uint32_t COLOR_WARMUP = 0x00C8FF;

float airQualityScore()
{
    if (!app.hasData)
        return 0.0f;
    return AirQuality::score(app.eco2, app.tvoc);
}

LedState ledState()
{
    if (otaUploadActive())
        return {COLOR_BOOT, LedMode::BlinkFast, "update", "Mise à jour du firmware en cours"};

    if (netApActive() && !netStaConnected())
        return {COLOR_AP, LedMode::Pulse, "ap", "Point d'accès de configuration actif"};

    if (netStaConnecting())
        return {COLOR_WIFI, LedMode::Blink, "wifi", "Connexion au Wi-Fi"};

    if (!app.ahtOk || !app.ensOk)
        return {COLOR_ERROR, LedMode::BlinkFast, "error", "Erreur capteur"};

    if (!app.hasData)
        return {COLOR_BOOT, LedMode::Solid, "boot", "Démarrage / attente de mesure"};

    if (app.validity == 1 || app.validity == 2)
        return {COLOR_WARMUP, LedMode::Solid, "warmup", "Préchauffage du capteur ENS160"};

    static const char *const codes[5] = {"aqi1", "aqi2", "aqi3", "aqi4", "aqi5"};
    static const char *const labels[5] = {"Air excellent", "Air bon", "Air moyen", "Air médiocre", "Air malsain"};
    static const char *const labelsNoMqtt[5] = {"Air excellent (MQTT déconnecté)", "Air bon (MQTT déconnecté)",
                                                "Air moyen (MQTT déconnecté)", "Air médiocre (MQTT déconnecté)",
                                                "Air malsain (MQTT déconnecté)"};

    const float score = airQualityScore();
    const int level = AirQuality::level(score) - 1;
    const bool mqttDown = netMqttEnabled() && !netMqttConnected();
    return {AirQuality::gradientColor(score), mqttDown ? LedMode::Blink : LedMode::Solid, codes[level],
            mqttDown ? labelsNoMqtt[level] : labels[level]};
}

const char *ledModeName(LedMode mode)
{
    switch (mode)
    {
    case LedMode::Blink:
        return "blink";
    case LedMode::BlinkFast:
        return "blinkfast";
    case LedMode::Pulse:
        return "pulse";
    default:
        return "solid";
    }
}

uint32_t ledOutputColor()
{
    return shownColor == 0xFFFFFFFF ? 0 : shownColor;
}

void ledBegin()
{
    strip.begin();
    strip.clear();
    strip.show();
    lastUpdateMs = millis();
}

void ledFlash()
{
    flashUntil = millis() + 120;
}

void ledUpdate()
{
    const unsigned long now = millis();
    const unsigned long dt = now - lastUpdateMs;
    if (dt < 15)
        return; // ~60 Hz is plenty
    lastUpdateMs = now;

    const LedState s = ledState();

    // Fade the displayed colour towards the target (first-order low-pass filter).
    const float a = 1.0f - expf(-(float)dt / FADE_TIME_CONSTANT_MS);
    curR += (((s.rgb >> 16) & 0xFF) - curR) * a;
    curG += (((s.rgb >> 8) & 0xFF) - curG) * a;
    curB += ((s.rgb & 0xFF) - curB) * a;

    float level = 1.0f; // 0..1 modulation of the selected mode
    switch (s.mode)
    {
    case LedMode::Blink:
        level = (now / 1000) % 2 ? 0.0f : 1.0f;
        break;
    case LedMode::BlinkFast:
        level = (now / 200) % 2 ? 0.0f : 1.0f;
        break;
    case LedMode::Pulse:
    {
        // smooth breathing over 2.5 s, between 10 % and 100 %
        const float phase = (now % 2500) / 2500.0f;
        level = 0.1f + 0.9f * (0.5f - 0.5f * cosf(phase * 2.0f * PI));
        break;
    }
    default:
        break;
    }

    float r = curR, g = curG, b = curB;
    if ((long)(flashUntil - now) > 0)
        r = g = b = 255.0f, level = 1.0f;

    const float k = level * settings.ledBrightness / 255.0f;
    const uint32_t color = Adafruit_NeoPixel::Color((uint8_t)(r * k + 0.5f), (uint8_t)(g * k + 0.5f),
                                                    (uint8_t)(b * k + 0.5f));
    if (color != shownColor)
    {
        shownColor = color;
        strip.setPixelColor(0, color);
        strip.show();
    }
}
