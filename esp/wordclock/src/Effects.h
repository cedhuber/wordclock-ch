#ifndef EFFECTS_H
#define EFFECTS_H

#include <Arduino.h>

// Animations and the scrolling text, selectable in the web UI instead of the clock.
namespace fx
{
    enum Mode : uint8_t
    {
        CLOCK = 0,
        CLOCK_POP, // clock, words pop up one by one (handled by WordClock, stored in StyleSettings)
        RAINBOW,
        CUBE,
        PLASMA,
        MATRIX_RAIN,
        STARFIELD,
        FIRE,
        GAME_OF_LIFE,
        RIPPLES,
        HEART,
        WORDS, // random words of the faceplate fade in and out, about 4 at a time
        TEXT,
        CYCLE, // all effects (and the text) one after another
        MODE_COUNT
    };

    const char *modeName(uint8_t mode);

    class Effects
    {
    public:
        static const uint8_t W = 12;
        static const uint8_t H = 11;

        Effects();
        uint8_t mode() const { return currentMode; }
        void setMode(uint8_t mode);
        // UTF-8, A-Z, 0-9, Ä Ö Ü, some punctuation, '*' or '♥' = heart.
        void setText(const char *text);
        // Advances the active effect; afterwards pixel() holds the new picture (full level).
        void draw(unsigned long now);
        uint32_t pixel(uint8_t x, uint8_t y) const { return px[y][x]; }
        // Word effects light only a few letters, so they use the clock brightness.
        bool usesClockBrightness() const { return currentMode != CLOCK && running == WORDS; }

    private:
        uint8_t currentMode;
        uint8_t running;          // effect that is drawn right now (differs from currentMode in CYCLE)
        unsigned long start;      // millis() when the running effect started
        bool first;               // first frame of the running effect
        uint32_t px[H][W];

        struct Glyph
        {
            const uint8_t *cols;
            uint8_t width;
            bool umlaut;
            bool heart;
        };
        Glyph glyphs[64];
        uint8_t glyphCount;
        uint16_t textColumns;

        void startEffect(uint8_t effect, unsigned long now);
        unsigned long durationOf(uint8_t effect) const;

        void clear();
        void set(int x, int y, uint8_t r, uint8_t g, uint8_t b);
        void setHue(int x, int y, uint16_t hue, uint8_t val = 255);

        void rainbow(unsigned long t);
        void cube(unsigned long t);
        void plasma(unsigned long t);
        void matrixRain(unsigned long t);
        void starfield(unsigned long t);
        void fire(unsigned long t);
        void gameOfLife(unsigned long t);
        void ripples(unsigned long t);
        void heart(unsigned long t);
        void words(unsigned long t);
        void scrollText(unsigned long t);
    };
}

#endif
