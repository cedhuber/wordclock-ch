#include "WordClock.h"
#include "Settings.h"
#include "SerialHelper.h"

const uint32_t COLORS[] = {
    0xFF0000,
    0x00FF00,
    0x0000FF,
    0xFFFF00,
    0xFF00FF,
    0x00FFFF,
    0xFFFFFF,
    0xA52A2A};

WordClock::WordClock(ClockDisplayHAL *clockDisplayHAL, NetworkManager *networkManager, GifPlayer *gifPlayer)
    : lastHour(-1), lastShownMinute(-1), lastShownHour(-1), clockDisplayHAL(clockDisplayHAL),
      networkManager(networkManager), gifPlayer(gifPlayer), gifDownloaded(false) {}

void WordClock::setup()
{
    downloadGIF();
}

void WordClock::downloadGIF()
{
#if ENABLE_GIF
    if (!gifDownloaded)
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
#ifdef WORD_COLOR
    return WORD_COLOR;
#else
    return COLORS[random(0, sizeof(COLORS) / sizeof(COLORS[0]))];
#endif
}

void WordClock::displayTime()
{
    struct tm currentTime = networkManager->getLocalTimeStruct();
    int hour = currentTime.tm_hour;
    int minute = currentTime.tm_min;

    if (hour == lastShownHour && minute == lastShownMinute)
        return;

    if (minute == 0 && hour != lastHour)
    {
        lastHour = hour;
        if (gifDownloaded)
        {
            gifPlayer->playGIF(4000);
        }
    }

    clockDisplayHAL->clearPixels(false);
    swiss::Phrase phrase = swiss::phraseFor(hour, minute, SHOW_MINUTE_DOTS);
    for (uint8_t i = 0; i < phrase.count; ++i)
    {
        clockDisplayHAL->displayWord(phrase.words[i], wordColor());
    }
    clockDisplayHAL->show();

    lastShownHour = hour;
    lastShownMinute = minute;
}
