#ifndef CLOCKDISPLAYHAL_H
#define CLOCKDISPLAYHAL_H

#include <Adafruit_NeoPixel.h>
#include "SwissTime.h"

class ClockDisplayHAL
{
public:
    static const uint16_t WIDTH = 12;
    static const uint16_t HEIGHT = 11;
    static const uint16_t NUM_LEDS = WIDTH * HEIGHT;

    ClockDisplayHAL(uint8_t pin, uint8_t brightness);
    Adafruit_NeoPixel pixels;
    void setup();
    void displayWord(swiss::Word word, uint32_t color);
    // Shows a full frame (indexed by strip index). With fade, blends from the last frame over ~0.8 s.
    void render(const uint32_t *frame, bool fade);
    // Must be called when something else (e.g. the GIF) drew to the pixels directly.
    void forgetLastFrame();
    uint16_t indexOf(uint8_t x, uint8_t y) { return cartesianToWordClockLEDStripIndex(x, y); }
    void setPixel(uint8_t x, uint8_t y, uint32_t color);
    void clearPixels(bool show = true);
    void show();

private:
    uint8_t brightness;
    uint32_t lastFrame[NUM_LEDS];

    uint16_t cartesianToWordClockLEDStripIndex(uint8_t x, uint8_t y);
};

#endif
