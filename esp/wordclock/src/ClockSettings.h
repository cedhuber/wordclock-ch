#ifndef CLOCK_SETTINGS_H
#define CLOCK_SETTINGS_H

#include <Arduino.h>
#include "Settings.h"

// Settings that can be changed in the web UI and are kept in flash.
struct ClockSettings
{
    uint8_t red = 255, green = 214, blue = 170; // word colour (warm white)
    bool randomColors = false;                   // random colour per word instead of the fixed one
    uint8_t dayBrightness = DEFAULT_DAY_BRIGHTNESS;     // percent
    uint8_t nightBrightness = DEFAULT_NIGHT_BRIGHTNESS; // percent, 0 = display off at night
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

// Effect settings, stored in their own flash area behind ClockSettings, so adding
// them did not reset the clock settings (and the WiFi) of existing clocks.
struct EffectSettings
{
    char scrollText[97] = "Sali Zäme!"; // UTF-8, up to 64 characters
    uint8_t brightness = 30;                  // percent, for the full-screen effects

    void load();
    void save();
};

extern EffectSettings effectSettings;

#endif

#ifndef EASTER_EGG_SETTINGS
#define EASTER_EGG_SETTINGS
#include <time.h>
// Easter egg: at a chosen moment the clock shows the hidden ECH HA DI GÄRN.
// Own flash area again, so the other settings stay untouched.
struct EasterEggSettings
{
    enum Repeat : uint8_t { ONCE = 0, YEARLY = 1, DAILY = 2 };
    bool enabled = false;
    uint16_t year = 2026;
    uint8_t month = 12, day = 24, hour = 18, minute = 0;
    uint8_t repeat = YEARLY;
    uint8_t durationMinutes = 15;
    uint8_t red = 255, green = 20, blue = 60;

    // True if the message should be shown at local time 'now'.
    bool activeAt(time_t now) const;
    void load();
    void save();
};

extern EasterEggSettings easterEgg;
#endif

#ifndef WIFI_SLOTS
#define WIFI_SLOTS
// Up to 3 WiFi networks. Network 1 lives in ClockSettings (so existing clocks keep it),
// networks 2 and 3 in their own flash area.
const int WIFI_COUNT = 3;
struct WifiExtra
{
    char ssid[WIFI_COUNT - 1][33] = {};
    char password[WIFI_COUNT - 1][65] = {};

    void load();
    void save();
};

extern WifiExtra wifiExtra;

const char *wifiSsid(int i);     // "" if the slot is empty; slot 0 falls back to WIFI_SSID from config.h
const char *wifiPassword(int i);
bool setWifi(int i, const char *ssid, const char *password); // true if something changed, does not save
#endif
