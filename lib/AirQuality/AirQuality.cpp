#include "AirQuality.h"

namespace AirQuality
{
    // Gradient stops for scores 1..5. A WS2812 green is much brighter than its red,
    // so yellow needs far less green than on a screen.
    static const uint8_t GRADIENT[5][3] = {
        {0, 255, 0},   // 1 excellent  : green
        {90, 255, 0},  // 2 good       : yellow-green
        {255, 150, 0}, // 3 moderate   : yellow
        {255, 50, 0},  // 4 poor       : orange
        {255, 0, 0},   // 5 unhealthy  : red
    };

    static const float ECO2_BREAKPOINTS[5] = {400, 600, 800, 1000, 1500};
    static const float TVOC_BREAKPOINTS[5] = {0, 65, 220, 660, 2200};

    static float clampScore(float s)
    {
        if (!(s >= 1.0f)) // also catches NaN
            return 1.0f;
        return s > 5.0f ? 5.0f : s;
    }

    float scoreFrom(float value, const float (&bp)[5])
    {
        if (!(value > bp[0])) // value <= bp[0] or NaN
            return 1.0f;
        for (int i = 1; i < 5; i++)
        {
            if (value < bp[i])
                return i + (value - bp[i - 1]) / (bp[i] - bp[i - 1]);
        }
        return 5.0f;
    }

    float eco2Score(float eco2) { return scoreFrom(eco2, ECO2_BREAKPOINTS); }

    float tvocScore(float tvoc) { return scoreFrom(tvoc, TVOC_BREAKPOINTS); }

    float score(float eco2, float tvoc)
    {
        const float a = eco2Score(eco2);
        const float b = tvocScore(tvoc);
        return clampScore(a > b ? a : b);
    }

    int level(float s)
    {
        const int l = (int)(clampScore(s) + 0.5f);
        return l < 1 ? 1 : (l > 5 ? 5 : l);
    }

    uint32_t gradientColor(float s)
    {
        const float x = clampScore(s) - 1.0f; // 0..4
        int i = (int)x;
        if (i > 3)
            i = 3;
        const float f = x - i;

        uint32_t rgb = 0;
        for (int c = 0; c < 3; c++)
        {
            const float v = GRADIENT[i][c] + (GRADIENT[i + 1][c] - GRADIENT[i][c]) * f;
            rgb = (rgb << 8) | (uint8_t)(v + 0.5f);
        }
        return rgb;
    }
}
