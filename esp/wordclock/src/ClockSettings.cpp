#include "ClockSettings.h"
#include <EEPROM.h>
#include "SerialHelper.h"

ClockSettings settings;
EffectSettings effectSettings;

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
    const size_t EEPROM_SIZE = 512;
    const size_t EFFECT_OFFSET = 256;
    const uint32_t EFFECT_MAGIC = 0x57434658; // "WCFX"
    struct StoredEffects
    {
        uint32_t magic;
        EffectSettings data;
        uint32_t checksum;
    };
    static_assert(sizeof(Stored) <= EFFECT_OFFSET, "ClockSettings too big");
    static_assert(EFFECT_OFFSET + sizeof(StoredEffects) <= EEPROM_SIZE, "EffectSettings too big");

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
