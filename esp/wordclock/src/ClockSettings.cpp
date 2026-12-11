#include "ClockSettings.h"
#include <EEPROM.h>
#include "SerialHelper.h"
#include "Settings.h"

ClockSettings settings;
EffectSettings effectSettings;
EasterEggSettings easterEgg;
WifiExtra wifiExtra;

namespace
{
    const uint32_t MAGIC = 0x57434831; // "WCH1", change when the struct layout changes
    struct Stored
    {
        uint32_t magic;
        ClockSettings data;
        uint32_t checksum;
    };

    // Both areas share one flash sector. Always open the full size, because a commit
    // rewrites the whole sector and would otherwise wipe the other area.
    const size_t EEPROM_SIZE = 1024;
    const size_t EFFECT_OFFSET = 256;
    const uint32_t EFFECT_MAGIC = 0x57434658; // "WCFX"
    struct StoredEffects
    {
        uint32_t magic;
        EffectSettings data;
        uint32_t checksum;
    };
    static_assert(sizeof(Stored) <= EFFECT_OFFSET, "ClockSettings too big");
    static_assert(EFFECT_OFFSET + sizeof(StoredEffects) <= 384, "EffectSettings too big");

    const size_t EGG_OFFSET = 384;
    const uint32_t EGG_MAGIC = 0x57434547; // "WCEG"
    struct StoredEgg
    {
        uint32_t magic;
        EasterEggSettings data;
        uint32_t checksum;
    };
    static_assert(EGG_OFFSET + sizeof(StoredEgg) <= 512, "EasterEggSettings too big");

    const size_t WIFI_OFFSET = 512;
    const uint32_t WIFI_MAGIC = 0x57435746; // "WCWF"
    struct StoredWifi
    {
        uint32_t magic;
        WifiExtra data;
        uint32_t checksum;
    };
    static_assert(WIFI_OFFSET + sizeof(StoredWifi) <= EEPROM_SIZE, "WifiExtra too big");

    uint32_t fnv(const void *data, size_t size)
    {
        const uint8_t *p = static_cast<const uint8_t *>(data);
        uint32_t sum = 2166136261u;
        for (size_t i = 0; i < size; ++i)
            sum = (sum ^ p[i]) * 16777619u;
        return sum;
    }

    uint32_t checksum(const ClockSettings &s)
    {
        const uint8_t *p = reinterpret_cast<const uint8_t *>(&s);
        uint32_t sum = 2166136261u;
        for (size_t i = 0; i < sizeof(ClockSettings); ++i)
            sum = (sum ^ p[i]) * 16777619u;
        return sum;
    }
}

bool ClockSettings::isNight(int hour) const
{
    if (nightStartHour == nightEndHour)
        return false;
    if (nightStartHour < nightEndHour)
        return hour >= nightStartHour && hour < nightEndHour;
    return hour >= nightStartHour || hour < nightEndHour; // e.g. 22:00-06:00
}

uint8_t ClockSettings::brightnessFor(int hour) const
{
    uint8_t percent = isNight(hour) ? nightBrightness : dayBrightness;
    if (percent > 100)
        percent = 100;
    return (uint16_t)percent * 255 / 100;
}

void ClockSettings::load()
{
    EEPROM.begin(EEPROM_SIZE);
    Stored stored;
    EEPROM.get(0, stored);
    EEPROM.end();
    if (stored.magic == MAGIC && stored.checksum == checksum(stored.data))
    {
        *this = stored.data;
        wifiSsid[sizeof(wifiSsid) - 1] = 0;
        wifiPassword[sizeof(wifiPassword) - 1] = 0;
        SERIAL_PRINTLN("Settings loaded");
    }
    else
    {
        *this = ClockSettings();
        SERIAL_PRINTLN("No stored settings, using defaults");
    }
}

void ClockSettings::save()
{
    Stored stored;
    stored.magic = MAGIC;
    stored.data = *this;
    stored.checksum = checksum(*this);
    EEPROM.begin(EEPROM_SIZE);
    EEPROM.put(0, stored);
    EEPROM.commit();
    EEPROM.end();
    SERIAL_PRINTLN("Settings saved");
}

void EffectSettings::load()
{
    EEPROM.begin(EEPROM_SIZE);
    StoredEffects stored;
    EEPROM.get(EFFECT_OFFSET, stored);
    EEPROM.end();
    if (stored.magic == EFFECT_MAGIC && stored.checksum == fnv(&stored.data, sizeof(EffectSettings)))
    {
        *this = stored.data;
        scrollText[sizeof(scrollText) - 1] = 0;
        if (strcmp(scrollText, "ECH HA DI GÄRN *") == 0) // old default, the message is the easter egg now
            strcpy(scrollText, EffectSettings().scrollText);
    }
    else
        *this = EffectSettings();
}

void EffectSettings::save()
{
    StoredEffects stored;
    stored.magic = EFFECT_MAGIC;
    stored.data = *this;
    stored.checksum = fnv(this, sizeof(EffectSettings));
    EEPROM.begin(EEPROM_SIZE);
    EEPROM.put(EFFECT_OFFSET, stored);
    EEPROM.commit();
    EEPROM.end();
}

// Seconds since the start of the egg moment (target), or -1 if it lies in the future.
static long secondsSince(time_t now, int year, int month, int day, int hour, int minute)
{
    struct tm t = {};
    t.tm_year = year - 1900;
    t.tm_mon = month - 1;
    t.tm_mday = day;
    t.tm_hour = hour;
    t.tm_min = minute;
    t.tm_isdst = -1;
    time_t target = mktime(&t);
    return now >= target ? (long)(now - target) : -1;
}

bool EasterEggSettings::activeAt(time_t now) const
{
    if (!enabled)
        return false;
    long window = (long)durationMinutes * 60;
    struct tm local;
    localtime_r(&now, &local);
    int y = local.tm_year + 1900;
    long s = -1;
    switch (repeat)
    {
    case ONCE:
        s = secondsSince(now, year, month, day, hour, minute);
        return s >= 0 && s < window;
    case YEARLY: // this year's moment, or last year's if the window crosses new year
        s = secondsSince(now, y, month, day, hour, minute);
        if (s < 0)
            s = secondsSince(now, y - 1, month, day, hour, minute);
        return s >= 0 && s < window;
    default: // DAILY: today's moment, or yesterday's if the window crosses midnight
        s = secondsSince(now, y, local.tm_mon + 1, local.tm_mday, hour, minute);
        if (s < 0)
            s = secondsSince(now, y, local.tm_mon + 1, local.tm_mday - 1, hour, minute);
        return s >= 0 && s < window;
    }
}

void EasterEggSettings::load()
{
    EEPROM.begin(EEPROM_SIZE);
    StoredEgg stored;
    EEPROM.get(EGG_OFFSET, stored);
    EEPROM.end();
    if (stored.magic == EGG_MAGIC && stored.checksum == fnv(&stored.data, sizeof(EasterEggSettings)))
        *this = stored.data;
    else
        *this = EasterEggSettings();
}

void EasterEggSettings::save()
{
    StoredEgg stored;
    memset(&stored, 0, sizeof(stored));
    stored.magic = EGG_MAGIC;
    stored.data = *this;
    stored.checksum = fnv(&stored.data, sizeof(EasterEggSettings));
    EEPROM.begin(EEPROM_SIZE);
    EEPROM.put(EGG_OFFSET, stored);
    EEPROM.commit();
    EEPROM.end();
}

void WifiExtra::load()
{
    EEPROM.begin(EEPROM_SIZE);
    StoredWifi stored;
    EEPROM.get(WIFI_OFFSET, stored);
    EEPROM.end();
    if (stored.magic == WIFI_MAGIC && stored.checksum == fnv(&stored.data, sizeof(WifiExtra)))
    {
        *this = stored.data;
        for (int i = 0; i < WIFI_COUNT - 1; ++i)
        {
            ssid[i][sizeof(ssid[i]) - 1] = 0;
            password[i][sizeof(password[i]) - 1] = 0;
        }
    }
    else
        *this = WifiExtra();
}

void WifiExtra::save()
{
    StoredWifi stored;
    stored.magic = WIFI_MAGIC;
    stored.data = *this;
    stored.checksum = fnv(this, sizeof(WifiExtra));
    EEPROM.begin(EEPROM_SIZE);
    EEPROM.put(WIFI_OFFSET, stored);
    EEPROM.commit();
    EEPROM.end();
}

const char *wifiSsid(int i)
{
    if (i == 0)
        return settings.wifiSsid[0] ? settings.wifiSsid : WIFI_SSID;
    return (i > 0 && i < WIFI_COUNT) ? wifiExtra.ssid[i - 1] : "";
}

const char *wifiPassword(int i)
{
    if (i == 0)
        return settings.wifiSsid[0] ? settings.wifiPassword : WIFI_PASSWORD;
    return (i > 0 && i < WIFI_COUNT) ? wifiExtra.password[i - 1] : "";
}

bool setWifi(int i, const char *newSsid, const char *newPassword)
{
    if (i < 0 || i >= WIFI_COUNT)
        return false;
    char *ss = i == 0 ? settings.wifiSsid : wifiExtra.ssid[i - 1];
    char *pw = i == 0 ? settings.wifiPassword : wifiExtra.password[i - 1];
    const size_t ssSize = sizeof(settings.wifiSsid), pwSize = sizeof(settings.wifiPassword);
    if (strlen(newSsid) >= ssSize || strlen(newPassword) >= pwSize)
        return false;
    if (strcmp(ss, newSsid) == 0 && strcmp(pw, newPassword) == 0)
        return false;
    memset(ss, 0, ssSize);
    memset(pw, 0, pwSize);
    strncpy(ss, newSsid, ssSize - 1);
    strncpy(pw, newPassword, pwSize - 1);
    return true;
}
