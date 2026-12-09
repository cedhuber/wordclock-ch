// LED strip test: checks every LED in red, green and blue before the strip is cut.
// Safe on USB power: only a few LEDs are lit at a time, at low brightness.
//
// Sequence (repeats):
//  1. One LED runs along the strip in red, then green, then blue.
//     A LED that stays dark or shows the wrong colour is broken, and every LED
//     after a broken data line stays dark too.
//  2. Every 10th LED lights white for 5 s (LED 0, 10, 20, ...) to help counting.
//  3. The whole strip lights dim white for 3 s.
// The serial monitor (115200 baud) prints the LED numbers.

#include <Arduino.h>
#include <Adafruit_NeoPixel.h>

#ifndef LED_PIN
#define LED_PIN 2 // NodeMCU D4
#endif

// 2 m with 74 LEDs/m = 148 LEDs. Extra LEDs that don't exist do no harm.
const uint16_t NUM_LEDS = 160;
const uint8_t LEVEL = 60;       // colour level for the running LED (0-255)
const uint8_t ALL_ON_LEVEL = 6; // dim white for the whole strip (~0.3 A on 160 LEDs)

Adafruit_NeoPixel strip(NUM_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);

void chase(uint32_t color, const char *name)
{
    Serial.printf("Running LED: %s\n", name);
    for (uint16_t i = 0; i < NUM_LEDS; ++i)
    {
        strip.clear();
        // a short tail of 3 LEDs makes the movement easier to follow
        for (uint8_t t = 0; t < 3 && t <= i; ++t)
            strip.setPixelColor(i - t, t == 0 ? color : 0);
        strip.setPixelColor(i, color);
        strip.show();
        if (i % 10 == 0)
            Serial.printf("  LED %u\n", i);
        delay(40);
        yield();
    }
}

void setup()
{
    Serial.begin(115200);
    delay(200);
    Serial.println("\nLED strip test");
    strip.begin();
    strip.clear();
    strip.show();
}

void loop()
{
    chase(strip.Color(LEVEL, 0, 0), "red");
    chase(strip.Color(0, LEVEL, 0), "green");
    chase(strip.Color(0, 0, LEVEL), "blue");

    Serial.println("Every 10th LED white (0, 10, 20, ...)");
    strip.clear();
    for (uint16_t i = 0; i < NUM_LEDS; i += 10)
        strip.setPixelColor(i, strip.Color(LEVEL, LEVEL, LEVEL));
    strip.show();
    delay(5000);

    Serial.println("All LEDs dim white");
    strip.fill(strip.Color(ALL_ON_LEVEL, ALL_ON_LEVEL, ALL_ON_LEVEL));
    strip.show();
    delay(3000);
    strip.clear();
    strip.show();
    delay(500);
}
