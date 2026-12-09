#ifndef GIF_PLAYER_H
#define GIF_PLAYER_H

#include <Arduino.h>
#include "Settings.h"
#if ENABLE_GIF
#include <AnimatedGIF.h>
#endif
#include "ClockDisplayHAL.h"

class GifPlayer
{
public:
    GifPlayer(ClockDisplayHAL *clockDisplayHAL);
    bool loadGIF(uint8_t *gifBuffer, size_t gifSize);
    void playGIF(unsigned long durationMs);

private:
    ClockDisplayHAL *clockDisplayHAL;
#if ENABLE_GIF
    AnimatedGIF gif;
    static void GIFDraw(GIFDRAW *pDraw);
#endif

    static GifPlayer *instance;
};

#endif
