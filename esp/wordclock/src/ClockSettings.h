#ifndef CLOCK_SETTINGS_H
#define CLOCK_SETTINGS_H

#include <Arduino.h>

// Settings that can be changed in the web UI and are kept in flash.
struct ClockSettings
{
    uint8_t red = 255, green = 214, blue = 170; // word colour (warm white)
    bool randomColors = false;                   // random colour per word instead of the fixed one
    uint8_t dayBrightness = 80;                  // percent
    uint8_t nightBrightness = 15;                // percent, 0 = display off at night
    uint8_t nightStartHour = 22;
    uint8_t nightEndHour = 6;                    // night mode off if start == end
    bool showMinuteDots = true;
    bool fade = true;                            // soft cross-fade when the words change
    char wifiSsid[33] = "";
    char wifiPassword[65] = "";

    bool isNight(int hour) const;
    uint8_t brightnessFor(int hour) const;       // 0-255
    uint32_t color() const { return ((uint32_t)red << 16) | ((uint32_t)green << 8) | blue; }

    void load();
    void save();
};

extern ClockSettings settings;

#endif
