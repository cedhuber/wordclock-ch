#ifndef CLOCKDISPLAYHAL_H
#define CLOCKDISPLAYHAL_H

#include "SwissTime.h"

#if defined(ESP8266)
// On the ESP8266 the LED data is sent by the I2S DMA hardware (always GPIO3 = RX),
// so WiFi interrupts can't disturb the timing and the blue ESP-12 LED on GPIO2 stays dark.
// Serial.begin() must come before begin(), Serial can only send from then on.
// Same interface as Adafruit_NeoPixel.
#include <NeoPixelBus.h>
class PixelDriver
{
public:
    PixelDriver(uint16_t count, uint8_t /*pin: always GPIO3 (RX)*/, int /*type*/) : bus(count), level(255) {}
    void begin() { bus.Begin(); }
    void show() { bus.Show(); }
    void clear() { bus.ClearTo(RgbColor(0)); }
    void setBrightness(uint8_t b) { level = b; }
    void setPixelColor(uint16_t i, uint32_t c)
    {
        bus.SetPixelColor(i, RgbColor(((c >> 16) & 0xFF) * level / 255, ((c >> 8) & 0xFF) * level / 255, (c & 0xFF) * level / 255));
    }
    static uint32_t Color(uint8_t r, uint8_t g, uint8_t b) { return ((uint32_t)r << 16) | ((uint32_t)g << 8) | b; }

private:
    NeoPixelBus<NeoGrbFeature, NeoEsp8266Dma800KbpsMethod> bus;
    uint8_t level;
};
#define PIXEL_TYPE 0
#else
#include <Adafruit_NeoPixel.h>
typedef Adafruit_NeoPixel PixelDriver;
#define PIXEL_TYPE (NEO_GRB + NEO_KHZ800)
#endif

class ClockDisplayHAL
{
public:
    static const uint16_t WIDTH = 12;
    static const uint16_t HEIGHT = 11;
    static const uint16_t NUM_LEDS = WIDTH * HEIGHT;

    ClockDisplayHAL(uint8_t pin, uint8_t brightness);
    PixelDriver pixels;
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
