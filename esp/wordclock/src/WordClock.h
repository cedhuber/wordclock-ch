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
    // Shows the hidden message for a few seconds, to try it out.
    void previewEasterEgg(unsigned long ms) { eggPreviewUntil = millis() + ms; eggPreview = true; }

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
    unsigned long eggPreviewUntil = 0;
    bool eggPreview = false;
    uint32_t frame[ClockDisplayHAL::NUM_LEDS];

    void downloadGIF();
    uint32_t wordColor();
    void drawWord(swiss::Word word, uint32_t color);
    void displayEffect();
    void displayEasterEgg();
};

#endif
