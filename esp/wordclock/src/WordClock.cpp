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
    if (effects->usesClockBrightness())
        brightness = settings.brightnessFor(networkManager->getLocalTimeStruct().tm_hour);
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
    if (effects->mode() != fx::CLOCK)
    {
        displayEffect();
        return;
    }
    updatePop();

    struct tm currentTime = networkManager->getLocalTimeStruct();
    int hour = currentTime.tm_hour;
    int minute = currentTime.tm_min;

    // While the setup hotspot is open, the minute dots blink blue every second.
    bool setupBlink = networkManager->isSetupMode() && (millis() / 1000) % 2 == 0;
    bool timeKnown = networkManager->hasTime();

    if (!forceRedraw && hour == lastShownHour && minute == lastShownMinute && setupBlink == lastSetupBlink)
        return;
    bool minuteChanged = hour != lastShownHour || minute != lastShownMinute;

#if ENABLE_GIF
    if (!gifDownloaded && minute % 15 == 0 && minuteChanged)
        downloadGIF(); // retry, e.g. if WiFi came up later
#endif
    if (minute == 0 && hour != lastHour && timeKnown)
    {
        lastHour = hour;
        if (gifDownloaded && settings.brightnessFor(hour) > 0)
        {
            gifPlayer->playGIF(4000);
            clockDisplayHAL->forgetLastFrame();
        }
    }

    memset(frame, 0, sizeof(frame));
    uint8_t brightness = settings.brightnessFor(hour);
    swiss::Phrase phrase = {};
    if (timeKnown && brightness > 0)
        phrase = swiss::phraseFor(hour, minute, settings.showMinuteDots);

    if (style.popWords && minuteChanged && !forceRedraw && !setupBlink && phrase.count > 0)
    {
        startPop(phrase, brightness);
        lastSetupBlink = setupBlink;
        lastShownHour = hour;
        lastShownMinute = minute;
        return;
    }
    popCount = popShown = 0;
    for (uint8_t i = 0; i < phrase.count; ++i)
    {
        wordColors[phrase.words[i]] = scale(wordColor(), brightness);
        drawWord(phrase.words[i], wordColors[phrase.words[i]]);
    }
    shownPhrase = phrase;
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

static bool contains(const swiss::Phrase &p, swiss::Word w)
{
    for (uint8_t i = 0; i < p.count; ++i)
        if (p.words[i] == w)
            return true;
    return false;
}

void WordClock::startPop(const swiss::Phrase &phrase, uint8_t brightness)
{
    // If only the minute dots changed, the words stay and just the new dot pops up.
    bool sameWords = true;
    for (uint8_t i = 0; i < phrase.count; ++i)
        if (phrase.words[i] < swiss::DOT_1 && !contains(shownPhrase, phrase.words[i]))
            sameWords = false;
    for (uint8_t i = 0; i < shownPhrase.count; ++i)
        if (shownPhrase.words[i] < swiss::DOT_1 && !contains(phrase, shownPhrase.words[i]))
            sameWords = false;

    popCount = 0;
    popShown = 0;
    for (uint8_t i = 0; i < phrase.count; ++i)
    {
        swiss::Word w = phrase.words[i];
        if (sameWords && contains(shownPhrase, w))
            popOrder[popCount++] = w; // already visible, shown right away
        else
            wordColors[w] = scale(wordColor(), brightness);
    }
    popShown = popCount;
    uint8_t keep = popCount;
    for (uint8_t i = 0; i < phrase.count; ++i)
        if (!(sameWords && contains(shownPhrase, phrase.words[i])))
            popOrder[popCount++] = phrase.words[i];
    for (uint8_t i = popCount - 1; i > keep; --i) // shuffle the new words
    {
        uint8_t j = keep + random(0, i - keep + 1);
        swiss::Word t = popOrder[i];
        popOrder[i] = popOrder[j];
        popOrder[j] = t;
    }
    shownPhrase = phrase;

    // Start from the words that stay (or a dark clock), then add one word at a time.
    memset(frame, 0, sizeof(frame));
    for (uint8_t i = 0; i < popShown; ++i)
        drawWord(popOrder[i], wordColors[popOrder[i]]);
    clockDisplayHAL->render(frame, false);
    popNext = millis() + (sameWords ? 0 : 400);
}

void WordClock::updatePop()
{
    if (popShown >= popCount || (long)(millis() - popNext) < 0)
        return;
    ++popShown;
    memset(frame, 0, sizeof(frame));
    for (uint8_t i = 0; i < popShown; ++i)
        drawWord(popOrder[i], wordColors[popOrder[i]]);
    clockDisplayHAL->render(frame, false);
    popNext = millis() + 350;
}
