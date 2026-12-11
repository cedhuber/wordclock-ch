#ifndef SETTINGS_H
#define SETTINGS_H

// Loads the user's config.h and fills in defaults for anything not set there.
#include "config.h"

// WiFi from config.h is only used until other credentials are saved in the web UI.
#ifndef WIFI_SSID
#define WIFI_SSID ""
#endif
#ifndef WIFI_PASSWORD
#define WIFI_PASSWORD ""
#endif

// Web UI: http://wortuhr.local in the home WiFi
#ifndef HOSTNAME
#define HOSTNAME "wortuhr"
#endif

// Open hotspot for the first setup (or when the home WiFi is not reachable)
#ifndef SETUP_AP_NAME
#define SETUP_AP_NAME "WORTUHR-SETUP"
#endif

#ifndef LED_PIN
#if defined(ESP8266)
#define LED_PIN 3 // NodeMCU pin RX (GPIO3), I2S DMA
#else
#define LED_PIN 13
#endif
#endif


// POSIX time zone string. Default: Switzerland (CET/CEST with automatic DST).
#ifndef TIMEZONE
#define TIMEZONE "CET-1CEST,M3.5.0,M10.5.0/3"
#endif

#ifndef NTP_SERVER
#define NTP_SERVER "ch.pool.ntp.org"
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
