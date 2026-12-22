#ifndef CLOCKDISPLAYHAL_H
#define CLOCKDISPLAYHAL_H

#include <Arduino.h>
#include "SwissTime.h"
#include "Settings.h"
#include "CurrentLimit.h"

#if defined(ESP8266)
// On the ESP8266 the LED data is sent by the I2S DMA hardware (always GPIO3 = RX),
// so WiFi interrupts can't disturb the timing and the blue ESP-12 LED on GPIO2 stays dark.
// Serial.begin() must come before begin(), Serial can only send from then on.
#include <NeoPixelBus.h>
class PixelOutput
{
public:
    PixelOutput(uint16_t count, uint8_t /*pin: always GPIO3 (RX)*/) : bus(count) {}
    void begin() { bus.Begin(); }
    void show() { bus.Show(); }
    void setPixelColor(uint16_t i, uint32_t c) { bus.SetPixelColor(i, RgbColor((c >> 16) & 0xFF, (c >> 8) & 0xFF, c & 0xFF)); }

private:
    NeoPixelBus<NeoGrbFeature, NeoEsp8266Dma800KbpsMethod> bus;
};
#else
#include <Adafruit_NeoPixel.h>
class PixelOutput : public Adafruit_NeoPixel
{
public:
    PixelOutput(uint16_t count, uint8_t pin) : Adafruit_NeoPixel(count, pin, NEO_GRB + NEO_KHZ800) {}
};
#endif

// The only way to the LEDs. Keeps the wanted frame and dims it in show() if it would need
// more than LED_MAX_MA. So the limit holds for the clock, fades, effects and GIFs alike.
template <uint16_t COUNT>
class LimitedPixels
{
public:
    LimitedPixels(uint8_t pin) : output(COUNT, pin) {}
    void begin() { output.begin(); }
    void clear() { memset(wanted, 0, sizeof(wanted)); }
    void setPixelColor(uint16_t i, uint32_t c)
    {
        if (i < COUNT)
            wanted[i] = c;
    }
    void show()
    {
        uint16_t factor = current::factorFor(wanted, COUNT, LED_MAX_MA);
        for (uint16_t i = 0; i < COUNT; ++i)
            output.setPixelColor(i, current::dim(wanted[i], factor));
        output.show();
    }
    static uint32_t Color(uint8_t r, uint8_t g, uint8_t b) { return ((uint32_t)r << 16) | ((uint32_t)g << 8) | b; }

private:
    PixelOutput output;
    uint32_t wanted[COUNT] = {};
};

class ClockDisplayHAL
{
public:
    static const uint16_t WIDTH = 12;
    static const uint16_t HEIGHT = 11;
    static const uint16_t NUM_LEDS = WIDTH * HEIGHT;

    ClockDisplayHAL(uint8_t pin);
    LimitedPixels<NUM_LEDS> pixels;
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
    uint32_t lastFrame[NUM_LEDS];

    uint16_t cartesianToWordClockLEDStripIndex(uint8_t x, uint8_t y);
};

#endif
