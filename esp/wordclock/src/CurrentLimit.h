#ifndef CURRENT_LIMIT_H
#define CURRENT_LIMIT_H

#include <stdint.h>

// Estimates the current of a WS2812B frame and dims it to stay below a limit.
// No Arduino dependencies, so it can be tested on a PC (test/host/test_current_limit.cpp).
namespace current
{
    // Worst case values, real strips usually need less.
    const uint32_t MA_PER_CHANNEL = 20; // one colour of one LED at 255
    const uint32_t MA_IDLE = 1;         // controller chip in every LED, also when it is dark

    inline uint32_t channelSum(uint32_t c) { return ((c >> 16) & 0xFF) + ((c >> 8) & 0xFF) + (c & 0xFF); }

    inline uint32_t frameSum(const uint32_t *px, uint16_t count)
    {
        uint32_t sum = 0;
        for (uint16_t i = 0; i < count; ++i)
            sum += channelSum(px[i]);
        return sum;
    }

    inline uint32_t milliamps(const uint32_t *px, uint16_t count)
    {
        return count * MA_IDLE + (frameSum(px, count) * MA_PER_CHANNEL + 254) / 255;
    }

    // Factor 0..256 for every colour value, 256 = the frame fits as it is.
    inline uint16_t factorFor(const uint32_t *px, uint16_t count, uint32_t maxMilliamps)
    {
        uint32_t idle = count * MA_IDLE;
        if (maxMilliamps <= idle)
            return 0;
        uint32_t allowed = (maxMilliamps - idle) * 255 / MA_PER_CHANNEL;
        uint32_t sum = frameSum(px, count);
        return sum <= allowed ? 256 : (uint16_t)(allowed * 256 / sum);
    }

    inline uint32_t dim(uint32_t c, uint16_t factor)
    {
        uint32_t r = (((c >> 16) & 0xFF) * factor) >> 8;
        uint32_t g = (((c >> 8) & 0xFF) * factor) >> 8;
        uint32_t b = ((c & 0xFF) * factor) >> 8;
        return (r << 16) | (g << 8) | b;
    }
}

#endif
