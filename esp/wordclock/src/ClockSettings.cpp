#include "ClockSettings.h"
#include <EEPROM.h>
#include "SerialHelper.h"

ClockSettings settings;

namespace
{
    const uint32_t MAGIC = 0x57434831; // "WCH1", change when the struct layout changes
    struct Stored
    {
        uint32_t magic;
        ClockSettings data;
        uint32_t checksum;
    };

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
    EEPROM.begin(sizeof(Stored));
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
    EEPROM.begin(sizeof(Stored));
    EEPROM.put(0, stored);
    EEPROM.commit();
    EEPROM.end();
    SERIAL_PRINTLN("Settings saved");
}
