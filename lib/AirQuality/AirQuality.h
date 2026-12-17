#pragma once

#include <stdint.h>

// Pure functions (no hardware access) computing the continuous air quality
// score and the matching LED colour. Covered by the unit tests in test/.

namespace AirQuality
{
    // Piecewise linear interpolation of value over 5 increasing breakpoints:
    // value <= bp[0] -> 1.0, value == bp[i] -> i + 1, value >= bp[4] -> 5.0
    float scoreFrom(float value, const float (&breakpoints)[5]);

    // eCO2 score (ppm), ENS160 datasheet rating: 400 / 600 / 800 / 1000 / 1500
    float eco2Score(float eco2);

    // TVOC score (ppb), UBA levels: 0 / 65 / 220 / 660 / 2200
    float tvocScore(float tvoc);

    // Continuous score from 1.0 (excellent) to 5.0 (unhealthy): worst of eCO2 and TVOC.
    float score(float eco2, float tvoc);

    // Nearest discrete level 1..5 of a score.
    int level(float score);

    // LED colour 0xRRGGBB of a score, interpolated along the green -> red gradient
    // (values tuned for a WS2812 LED).
    uint32_t gradientColor(float score);
}
