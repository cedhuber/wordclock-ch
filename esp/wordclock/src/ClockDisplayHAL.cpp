#include "ClockDisplayHAL.h"

ClockDisplayHAL::ClockDisplayHAL(uint8_t pin, uint8_t brightness)
    : pixels(NUM_LEDS, pin, NEO_GRB + NEO_KHZ800), brightness(brightness)
{
}

void ClockDisplayHAL::setup()
{
    forgetLastFrame();
    pixels.setBrightness(brightness);
    pixels.begin();
    pixels.show();
}

void ClockDisplayHAL::displayWord(swiss::Word word, uint32_t color)
{
    const swiss::WordPosition &pos = swiss::POSITIONS[word];
    for (uint8_t i = 0; i < pos.len; ++i)
    {
        setPixel(pos.col + i, pos.row, color);
    }
}

uint16_t ClockDisplayHAL::cartesianToWordClockLEDStripIndex(uint8_t x, uint8_t y)
{
    uint16_t row_index;
    uint16_t index;

    if (y % 2 == 0)
    {
        row_index = NUM_LEDS - (y * WIDTH);
        index = row_index - (x + 1);
    }
    else
    {
        row_index = NUM_LEDS - ((y + 1) * WIDTH);
        index = row_index + x;
    }

    if (index < 0 || index >= NUM_LEDS)
    {
        return 0;
    }

    return index;
}

void ClockDisplayHAL::setPixel(uint8_t x, uint8_t y, uint32_t color)
{
    uint16_t index = cartesianToWordClockLEDStripIndex(x, y);
    pixels.setPixelColor(index, color);
}

void ClockDisplayHAL::clearPixels(bool show)
{
    pixels.clear();
    if (show)
    {
        pixels.show();
    }
}

void ClockDisplayHAL::show()
{
    pixels.show();
}
void ClockDisplayHAL::forgetLastFrame()
{
    memset(lastFrame, 0, sizeof(lastFrame));
}

static uint32_t blend(uint32_t a, uint32_t b, uint16_t t) // t: 0..256
{
    uint32_t out = 0;
    for (int shift = 0; shift <= 16; shift += 8)
    {
        int ca = (a >> shift) & 0xFF, cb = (b >> shift) & 0xFF;
        out |= (uint32_t)((ca * (256 - t) + cb * t) >> 8) << shift;
    }
    return out;
}

void ClockDisplayHAL::render(const uint32_t *frame, bool fade)
{
    if (fade)
    {
        const int steps = 32;
        for (int s = 1; s < steps; ++s)
        {
            uint16_t t = s * 256 / steps;
            for (uint16_t i = 0; i < NUM_LEDS; ++i)
                pixels.setPixelColor(i, blend(lastFrame[i], frame[i], t));
            pixels.show();
            delay(25);
        }
    }
    for (uint16_t i = 0; i < NUM_LEDS; ++i)
    {
        pixels.setPixelColor(i, frame[i]);
        lastFrame[i] = frame[i];
    }
    pixels.show();
}
