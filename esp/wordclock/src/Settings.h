#ifndef SETTINGS_H
#define SETTINGS_H

// Loads the user's config.h and fills in defaults for anything not set there.
#include "config.h"

#ifndef LED_PIN
#if defined(ESP8266)
#define LED_PIN 2 // NodeMCU pin D4
#else
#define LED_PIN 13
#endif
#endif

#ifndef LED_BRIGHTNESS
#define LED_BRIGHTNESS 255
#endif

// POSIX time zone string. Default: Switzerland (CET/CEST with automatic DST).
#ifndef TIMEZONE
#define TIMEZONE "CET-1CEST,M3.5.0,M10.5.0/3"
#endif

#ifndef NTP_SERVER
#define NTP_SERVER "ch.pool.ntp.org"
#endif

#ifndef SHOW_MINUTE_DOTS
#define SHOW_MINUTE_DOTS 1
#endif

// The hourly GIF needs ~60 KB RAM; too much for an ESP8266.
#ifndef ENABLE_GIF
#if defined(ESP8266)
#define ENABLE_GIF 0
#else
#define ENABLE_GIF 1
#endif
#endif

#ifndef GIF_URL
#define GIF_URL "https://raw.githubusercontent.com/johniak/word-clock/refs/heads/main/raspberry-pi/heart_art_small.gif"
#endif

#endif
