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
    // Test run: shows every time (5-minute steps over 12 hours, plus the minute dots), one per second.
    void setDebug(bool on) { debugMode = on; debugStart = millis(); forceRedraw = true; }
    bool isDebug() const { return debugMode; }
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
    bool debugMode = false;
    unsigned long debugStart = 0;
    uint32_t frame[ClockDisplayHAL::NUM_LEDS];

    void downloadGIF();
    uint32_t wordColor();
    void drawWord(swiss::Word word, uint32_t color);
    void displayEffect();
    void displayEasterEgg();
};

#endif
