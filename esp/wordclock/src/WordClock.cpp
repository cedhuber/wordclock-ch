#include "WordClock.h"
#include "Settings.h"
#include "SerialHelper.h"
#include "ClockSettings.h"
#include <math.h>

const uint32_t COLORS[] = {
    0xFF0000,
    0x00FF00,
    0x0000FF,
    0xFFFF00,
    0xFF00FF,
    0x00FFFF,
    0xFFFFFF,
    0xA52A2A};

WordClock::WordClock(ClockDisplayHAL *clockDisplayHAL, NetworkManager *networkManager, GifPlayer *gifPlayer, fx::Effects *effects)
    : lastHour(-1), lastShownMinute(-1), lastShownHour(-1), forceRedraw(true), lastSetupBlink(false),
      clockDisplayHAL(clockDisplayHAL), networkManager(networkManager), gifPlayer(gifPlayer), effects(effects),
      gifDownloaded(false), lastEffectFrame(0) {}

void WordClock::setup()
{
    downloadGIF();
}

void WordClock::downloadGIF()
{
#if ENABLE_GIF
    if (!gifDownloaded && networkManager->isConnected())
    {
        if (networkManager->downloadGIF(GIF_URL))
        {
            uint8_t *gifBuffer = networkManager->getGifBuffer();
            size_t gifSize = networkManager->getGifBufferSize();
            if (gifSize > 0 && gifBuffer != nullptr && gifPlayer->loadGIF(gifBuffer, gifSize))
            {
                gifDownloaded = true;
                SERIAL_PRINTLN("GIF downloaded and loaded successfully.");
            }
        }
        else
        {
            SERIAL_PRINTLN("Failed to download GIF.");
        }
    }
#endif
}

uint32_t WordClock::wordColor()
{
    if (settings.randomColors)
        return COLORS[random(0, sizeof(COLORS) / sizeof(COLORS[0]))];
    return settings.color();
}

static uint32_t scale(uint32_t color, uint8_t brightness)
{
    uint32_t r = ((color >> 16) & 0xFF) * brightness / 255;
    uint32_t g = ((color >> 8) & 0xFF) * brightness / 255;
    uint32_t b = (color & 0xFF) * brightness / 255;
    return (r << 16) | (g << 8) | b;
}

void WordClock::drawWord(swiss::Word word, uint32_t color)
{
    const swiss::WordPosition &pos = swiss::POSITIONS[word];
    for (uint8_t i = 0; i < pos.len; ++i)
        frame[clockDisplayHAL->indexOf(pos.col + i, pos.row)] = color;
}

// Full-screen effect or scrolling text instead of the time, about 40 frames per second.
void WordClock::displayEffect()
{
    unsigned long now = millis();
    if (now - lastEffectFrame < 25)
        return;
    lastEffectFrame = now;
    effects->draw(now);
    uint8_t brightness = (uint16_t)(effectSettings.brightness > 100 ? 100 : effectSettings.brightness) * 255 / 100;
    for (uint8_t y = 0; y < fx::Effects::H; ++y)
        for (uint8_t x = 0; x < fx::Effects::W; ++x)
            frame[clockDisplayHAL->indexOf(x, y)] = scale(effects->pixel(x, y), brightness);
    clockDisplayHAL->render(frame, false);
    forceRedraw = true; // show the time right away when the clock mode comes back
}

// ECH HA DI GÄRN, slowly pulsing.
void WordClock::displayEasterEgg()
{
    unsigned long now = millis();
    if (now - lastEffectFrame < 25)
        return;
    lastEffectFrame = now;
    float pulse = 0.6f + 0.4f * sinf(now / 600.0f);
    uint8_t brightness = (uint8_t)(settings.brightnessFor(12) * pulse); // day brightness, also at night
    uint32_t color = scale(((uint32_t)easterEgg.red << 16) | ((uint32_t)easterEgg.green << 8) | easterEgg.blue, brightness);
    memset(frame, 0, sizeof(frame));
    for (uint8_t w = 0; w < swiss::SECRET_COUNT; ++w)
        for (uint8_t i = 0; i < swiss::SECRET[w].len; ++i)
            frame[clockDisplayHAL->indexOf(swiss::SECRET[w].col + i, swiss::SECRET[w].row)] = color;
    clockDisplayHAL->render(frame, false);
    forceRedraw = true;
}

void WordClock::displayTime()
{
    if (eggPreview && (long)(millis() - eggPreviewUntil) >= 0)
        eggPreview = false;
    if (eggPreview || (networkManager->hasTime() && easterEgg.activeAt(time(nullptr))))
    {
        displayEasterEgg();
        return;
    }
    if (effects->mode() != fx::CLOCK && !debugMode)
    {
        displayEffect();
        return;
    }

    struct tm currentTime = networkManager->getLocalTimeStruct();
    int hour = currentTime.tm_hour;
    int minute = currentTime.tm_min;
    if (debugMode)
    {
        unsigned long step = ((millis() - debugStart) / 1000) % 144;
        hour = step / 12 + 1;                    // 1 ... 12
        minute = (step % 12) * 5 + step % 5;     // every 5-minute phrase, dots 0-4 cycling
    }

    // While the setup hotspot is open, the minute dots blink blue every second.
    bool setupBlink = networkManager->isSetupMode() && (millis() / 1000) % 2 == 0;
    bool timeKnown = networkManager->hasTime() || debugMode;

    if (!forceRedraw && hour == lastShownHour && minute == lastShownMinute && setupBlink == lastSetupBlink)
        return;
    bool minuteChanged = hour != lastShownHour || minute != lastShownMinute;

#if ENABLE_GIF
    if (!gifDownloaded && minute % 15 == 0 && minuteChanged)
        downloadGIF(); // retry, e.g. if WiFi came up later
#endif
    if (minute == 0 && hour != lastHour && timeKnown && !debugMode)
    {
        lastHour = hour;
        if (gifDownloaded && settings.brightnessFor(hour) > 0)
        {
            gifPlayer->playGIF(4000);
            clockDisplayHAL->forgetLastFrame();
        }
    }

    memset(frame, 0, sizeof(frame));
    uint8_t brightness = settings.brightnessFor(debugMode ? 12 : hour); // test run always at day brightness
    if (timeKnown && brightness > 0)
    {
        swiss::Phrase phrase = swiss::phraseFor(hour, minute, settings.showMinuteDots);
        for (uint8_t i = 0; i < phrase.count; ++i)
            drawWord(phrase.words[i], scale(wordColor(), brightness));
    }
    if (setupBlink)
    {
        for (int d = swiss::DOT_1; d <= swiss::DOT_4; ++d)
            drawWord(static_cast<swiss::Word>(d), 0x000060);
    }

    clockDisplayHAL->render(frame, settings.fade && minuteChanged && !forceRedraw);

    forceRedraw = false;
    lastSetupBlink = setupBlink;
    lastShownHour = hour;
    lastShownMinute = minute;
}
