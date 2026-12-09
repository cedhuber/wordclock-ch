#ifndef WORDCLOCK_H
#define WORDCLOCK_H

#include <Arduino.h>
#include "ClockDisplayHAL.h"
#include "NetworkManager.h"
#include "GifPlayer.h"
#include "SwissTime.h"
#include "Effects.h"

class WordClock
{
public:
    WordClock(ClockDisplayHAL *clockDisplayHAL, NetworkManager *networkManager, GifPlayer *gifPlayer, fx::Effects *effects);
    void setup();
    void displayTime();
    // Redraw on the next call, e.g. after the settings changed.
    void invalidate() { forceRedraw = true; }

private:
    int lastHour;
    int lastShownMinute;
    int lastShownHour;
    bool forceRedraw;
    bool lastSetupBlink;
    ClockDisplayHAL *clockDisplayHAL;
    NetworkManager *networkManager;
    GifPlayer *gifPlayer;
    fx::Effects *effects;
    bool gifDownloaded;
    unsigned long lastEffectFrame;
    uint32_t frame[ClockDisplayHAL::NUM_LEDS];

    void downloadGIF();
    uint32_t wordColor();
    void drawWord(swiss::Word word, uint32_t color);
    void displayEffect();
};

#endif
