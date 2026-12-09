// LED strip test: checks every LED in red, green and blue before the strip is cut.
// Safe on USB power: only a few LEDs are lit at a time, at low brightness.
//
// Sequence (repeats):
//  1. One LED runs along the strip, 1 s per LED; each LED shows red, green, blue.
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

// Each LED shows red, green and blue for 1/3 s each (1 s per LED), then the next one.
void walk()
{
    Serial.println("Running LED: red / green / blue, 1 s per LED");
    const uint32_t colors[3] = {strip.Color(LEVEL, 0, 0), strip.Color(0, LEVEL, 0), strip.Color(0, 0, LEVEL)};
    for (uint16_t i = 0; i < NUM_LEDS; ++i)
    {
        Serial.printf("  LED %u\n", i);
        for (uint8_t c = 0; c < 3; ++c)
        {
            strip.clear();
            strip.setPixelColor(i, colors[c]);
            strip.show();
            delay(333);
        }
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
    walk();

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
