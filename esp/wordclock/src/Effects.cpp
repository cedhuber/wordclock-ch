#include "Effects.h"
#include <math.h>
#include <string.h>
#include "SwissTime.h"
#include "ClockSettings.h"

namespace fx
{
    static const char *const NAMES[MODE_COUNT] = {
        "Uhr", "Uhr (Wörter aufpoppen)", "Regenbogen", "3D-Würfel", "Plasma", "Matrix-Regen", "Sternenflug",
        "Feuer", "Game of Life", "Wellen", "Herz", "Wortspiel", "Lauftext", "Alle durchlaufen"};

    const char *modeName(uint8_t mode) { return mode < MODE_COUNT ? NAMES[mode] : ""; }

    static const unsigned long EFFECT_MS = 15000; // per effect in CYCLE
    static const unsigned long TEXT_STEP_MS = 110; // per column of the scrolling text

    // ---------- 5x7 font, one byte per column, bit 0 = top row ----------

    static const uint8_t FONT_AZ[26][5] = {
        {0x7E, 0x11, 0x11, 0x11, 0x7E}, {0x7F, 0x49, 0x49, 0x49, 0x36}, {0x3E, 0x41, 0x41, 0x41, 0x22}, // A B C
        {0x7F, 0x41, 0x41, 0x22, 0x1C}, {0x7F, 0x49, 0x49, 0x49, 0x41}, {0x7F, 0x09, 0x09, 0x09, 0x01}, // D E F
        {0x3E, 0x41, 0x49, 0x49, 0x7A}, {0x7F, 0x08, 0x08, 0x08, 0x7F}, {0x00, 0x41, 0x7F, 0x41, 0x00}, // G H I
        {0x20, 0x40, 0x41, 0x3F, 0x01}, {0x7F, 0x08, 0x14, 0x22, 0x41}, {0x7F, 0x40, 0x40, 0x40, 0x40}, // J K L
        {0x7F, 0x02, 0x0C, 0x02, 0x7F}, {0x7F, 0x04, 0x08, 0x10, 0x7F}, {0x3E, 0x41, 0x41, 0x41, 0x3E}, // M N O
        {0x7F, 0x09, 0x09, 0x09, 0x06}, {0x3E, 0x41, 0x51, 0x21, 0x5E}, {0x7F, 0x09, 0x19, 0x29, 0x46}, // P Q R
        {0x46, 0x49, 0x49, 0x49, 0x31}, {0x01, 0x01, 0x7F, 0x01, 0x01}, {0x3F, 0x40, 0x40, 0x40, 0x3F}, // S T U
        {0x1F, 0x20, 0x40, 0x20, 0x1F}, {0x3F, 0x40, 0x38, 0x40, 0x3F}, {0x63, 0x14, 0x08, 0x14, 0x63}, // V W X
        {0x07, 0x08, 0x70, 0x08, 0x07}, {0x61, 0x51, 0x49, 0x45, 0x43},                                 // Y Z
    };
    static const uint8_t FONT_09[10][5] = {
        {0x3E, 0x51, 0x49, 0x45, 0x3E}, {0x00, 0x42, 0x7F, 0x40, 0x00}, {0x72, 0x49, 0x49, 0x49, 0x46},
        {0x21, 0x41, 0x49, 0x4D, 0x33}, {0x18, 0x14, 0x12, 0x7F, 0x10}, {0x27, 0x45, 0x45, 0x45, 0x39},
        {0x3C, 0x4A, 0x49, 0x49, 0x31}, {0x41, 0x21, 0x11, 0x09, 0x07}, {0x36, 0x49, 0x49, 0x49, 0x36},
        {0x46, 0x49, 0x49, 0x29, 0x1E},
    };
    static const uint8_t HEART_GLYPH[5] = {0x06, 0x0F, 0x1E, 0x0F, 0x06};
    static const uint8_t SPACE_GLYPH[5] = {0, 0, 0, 0, 0};
    static const uint8_t BANG[1] = {0x5F};
    static const uint8_t DOT[1] = {0x60};
    static const uint8_t COMMA[2] = {0x40, 0x30};
    static const uint8_t COLON[1] = {0x36};
    static const uint8_t DASH[3] = {0x08, 0x08, 0x08};
    static const uint8_t PLUS[5] = {0x08, 0x08, 0x3E, 0x08, 0x08};
    static const uint8_t QUESTION[5] = {0x02, 0x01, 0x59, 0x09, 0x06};
    static const uint8_t APOSTROPHE[1] = {0x03};

    Effects::Effects() : currentMode(CLOCK), running(RAINBOW), start(0), first(true), glyphCount(0), textColumns(0)
    {
        memset(px, 0, sizeof(px));
    }

    void Effects::setMode(uint8_t mode)
    {
        if (mode >= MODE_COUNT || mode == CLOCK_POP)
            mode = CLOCK;
        currentMode = mode;
        if (mode != CLOCK)
            startEffect(mode == CYCLE ? (uint8_t)RAINBOW : mode, millis());
    }

    void Effects::startEffect(uint8_t effect, unsigned long now)
    {
        running = effect;
        start = now;
        first = true;
        clear();
    }

    unsigned long Effects::durationOf(uint8_t effect) const
    {
        if (effect == TEXT) // one full pass of the text
            return (unsigned long)(textColumns + W) * TEXT_STEP_MS;
        return EFFECT_MS;
    }

    void Effects::setText(const char *text)
    {
        glyphCount = 0;
        textColumns = 0;
        const unsigned char *p = (const unsigned char *)text;
        while (*p && glyphCount < sizeof(glyphs) / sizeof(glyphs[0]))
        {
            Glyph g = {SPACE_GLYPH, 3, false, false};
            unsigned char c = *p++;
            if (c >= 'a' && c <= 'z')
                c -= 'a' - 'A';
            if (c >= 'A' && c <= 'Z')
                g = {FONT_AZ[c - 'A'], 5, false, false};
            else if (c >= '0' && c <= '9')
                g = {FONT_09[c - '0'], 5, false, false};
            else if (c == '*')
                g = {HEART_GLYPH, 5, false, true};
            else if (c == '!') g = {BANG, 1, false, false};
            else if (c == '.') g = {DOT, 1, false, false};
            else if (c == ',') g = {COMMA, 2, false, false};
            else if (c == ':') g = {COLON, 1, false, false};
            else if (c == '-') g = {DASH, 3, false, false};
            else if (c == '+') g = {PLUS, 5, false, false};
            else if (c == '?') g = {QUESTION, 5, false, false};
            else if (c == '\'') g = {APOSTROPHE, 1, false, false};
            else if (c == 0xC3 && *p) // Ä Ö Ü ä ö ü
            {
                unsigned char d = *p++;
                char base = (d == 0x84 || d == 0xA4) ? 'A' : (d == 0x96 || d == 0xB6) ? 'O' : (d == 0x9C || d == 0xBC) ? 'U' : 0;
                if (base)
                    g = {FONT_AZ[base - 'A'], 5, true, false};
            }
            else if (c == 0xE2 && p[0] == 0x99 && p[1] == 0xA5) // ♥
            {
                p += 2;
                g = {HEART_GLYPH, 5, false, true};
            }
            else if (c >= 0x80) // skip the rest of an unknown UTF-8 character
            {
                while ((*p & 0xC0) == 0x80)
                    ++p;
            }
            glyphs[glyphCount++] = g;
            textColumns += g.width + 1;
        }
    }

    void Effects::draw(unsigned long now)
    {
        if (currentMode == CLOCK)
            return;
        if (currentMode == CYCLE && now - start > durationOf(running))
        {
            uint8_t next = running + 1;
            if (next == TEXT && glyphCount == 0)
                ++next;
            if (next > TEXT)
                next = RAINBOW;
            startEffect(next, now);
        }
        unsigned long t = now - start;
        switch (running)
        {
        case RAINBOW: rainbow(t); break;
        case CUBE: cube(t); break;
        case PLASMA: plasma(t); break;
        case MATRIX_RAIN: matrixRain(t); break;
        case STARFIELD: starfield(t); break;
        case FIRE: fire(t); break;
        case GAME_OF_LIFE: gameOfLife(t); break;
        case RIPPLES: ripples(t); break;
        case HEART: heart(t); break;
        case WORDS: words(t); break;
        case TEXT: scrollText(t); break;
        }
        first = false;
    }

    // ---------- helpers ----------

    void Effects::clear() { memset(px, 0, sizeof(px)); }

    void Effects::set(int x, int y, uint8_t r, uint8_t g, uint8_t b)
    {
        if (x < 0 || y < 0 || x >= W || y >= H)
            return;
        px[y][x] = ((uint32_t)r << 16) | ((uint32_t)g << 8) | b;
    }

    // hue 0-65535 like Adafruit_NeoPixel::ColorHSV, full saturation
    void Effects::setHue(int x, int y, uint16_t hue, uint8_t val)
    {
        uint32_t h = ((uint32_t)hue * 1530 + 32768) / 65536; // 0..1530
        uint8_t r, g, b;
        if (h < 255) { r = 255; g = h; b = 0; }
        else if (h < 510) { r = 510 - h; g = 255; b = 0; }
        else if (h < 765) { r = 0; g = 255; b = h - 510; }
        else if (h < 1020) { r = 0; g = 1020 - h; b = 255; }
        else if (h < 1275) { r = h - 1020; g = 0; b = 255; }
        else if (h < 1530) { r = 255; g = 0; b = 1530 - h; }
        else { r = 255; g = 0; b = 0; }
        set(x, y, r * val / 255, g * val / 255, b * val / 255);
    }

    // ---------- effects ----------

    void Effects::rainbow(unsigned long t)
    {
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < W; ++x)
                setHue(x, y, (x + y) * 3000 + t * 20);
    }

    void Effects::plasma(unsigned long t)
    {
        float ts = t / 1000.0f;
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < W; ++x)
            {
                float v = sinf(x * 0.5f + ts) + sinf(y * 0.4f - ts * 1.3f) +
                          sinf((x + y) * 0.3f + ts * 0.7f) + sinf(sqrtf((x - 5.5f) * (x - 5.5f) + (y - 5) * (y - 5)) * 0.8f - ts * 2);
                setHue(x, y, (uint16_t)((v + 4) * 8192));
            }
    }

    void Effects::matrixRain(unsigned long t)
    {
        static uint8_t head[W], speed[W], buf[W][H];
        static unsigned long last = 0;
        if (first)
        {
            memset(speed, 0, sizeof(speed));
            memset(buf, 0, sizeof(buf));
            last = t;
        }
        if (t - last < 60 && !first)
            return;
        last = t;
        for (int x = 0; x < W; ++x)
        {
            for (int y = 0; y < H; ++y)
                buf[x][y] = buf[x][y] * 3 / 4; // fade trail
            if (speed[x] == 0)
            {
                if (random(12) == 0)
                {
                    speed[x] = random(1, 3);
                    head[x] = 0;
                }
                continue;
            }
            if ((t / 60) % speed[x] == 0)
            {
                if (head[x] < H)
                    buf[x][head[x]] = 255;
                if (++head[x] > H + 3)
                    speed[x] = 0;
            }
        }
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < W; ++x)
            {
                bool isHead = speed[x] && head[x] == y + 1;
                set(x, y, isHead ? 180 : 0, buf[x][y], isHead ? 180 : 0);
            }
    }

    void Effects::fire(unsigned long t)
    {
        static uint8_t heat[W][H];
        static unsigned long last = 0;
        if (first)
        {
            memset(heat, 0, sizeof(heat));
            last = t;
        }
        if (t - last < 50 && !first)
            return;
        last = t;
        for (int x = 0; x < W; ++x)
        {
            for (int y = 0; y < H; ++y) // cool down
            {
                int v = (int)heat[x][y] - (int)random(0, 30);
                heat[x][y] = v < 0 ? 0 : v;
            }
            for (int y = 0; y < H - 1; ++y) // heat rises (y = 0 is the top)
            {
                int y2 = y + 2 < H ? y + 2 : H - 1, xl = x > 0 ? x - 1 : 0, xr = x < W - 1 ? x + 1 : W - 1;
                heat[x][y] = (heat[x][y + 1] + heat[x][y2] + heat[xl][y + 1] + heat[xr][y + 1]) / 4;
            }
            if (random(3) == 0) // new sparks at the bottom
                heat[x][H - 1] = random(160, 255);
        }
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < W; ++x)
            {
                int h = heat[x][y];
                int r = h * 3 > 255 ? 255 : h * 3;
                int g = h > 85 ? ((h - 85) * 3 > 255 ? 255 : (h - 85) * 3) : 0;
                int b = h > 170 ? (h - 170) * 3 : 0;
                set(x, y, r, g, b);
            }
    }

    // Solid cube, one colour per face (a wireframe is unreadable on 12 x 11).
    static bool insideQuad(const float *qx, const float *qy, float x, float y)
    {
        bool pos = false, neg = false;
        for (int i = 0; i < 4; ++i)
        {
            int j = (i + 1) % 4;
            float c = (qx[j] - qx[i]) * (y - qy[i]) - (qy[j] - qy[i]) * (x - qx[i]);
            if (c > 0) pos = true;
            if (c < 0) neg = true;
        }
        return !(pos && neg);
    }

    void Effects::cube(unsigned long t)
    {
        static const int8_t V[8][3] = {{-1, -1, -1}, {1, -1, -1}, {1, 1, -1}, {-1, 1, -1},
                                       {-1, -1, 1},  {1, -1, 1},  {1, 1, 1},  {-1, 1, 1}};
        static const uint8_t F[6][4] = {{0, 1, 2, 3}, {4, 5, 6, 7}, {0, 1, 5, 4},
                                        {3, 2, 6, 7}, {0, 3, 7, 4}, {1, 2, 6, 5}};
        static const uint16_t FACE_HUE[6] = {0, 10923, 21845, 32768, 43690, 54613};
        float a = t * 0.0009f, b = t * 0.0013f;
        float px2[8], py2[8], pz[8];
        for (int i = 0; i < 8; ++i)
        {
            float x = V[i][0], y = V[i][1], z = V[i][2];
            float y1 = y * cosf(a) - z * sinf(a), z1 = y * sinf(a) + z * cosf(a);
            float x2 = x * cosf(b) + z1 * sinf(b), z2 = -x * sinf(b) + z1 * cosf(b);
            float f = 8.0f / (z2 + 6.0f);
            px2[i] = 5.5f + x2 * f * 2.6f;
            py2[i] = 5.0f + y1 * f * 2.6f;
            pz[i] = z2;
        }
        clear();
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < W; ++x)
            {
                float best = 1e9f;
                int face = -1;
                for (int f = 0; f < 6; ++f)
                {
                    float qx[4], qy[4], depth = 0;
                    for (int k = 0; k < 4; ++k)
                    {
                        qx[k] = px2[F[f][k]];
                        qy[k] = py2[F[f][k]];
                        depth += pz[F[f][k]];
                    }
                    if (depth < best && insideQuad(qx, qy, x, y))
                    {
                        best = depth;
                        face = f;
                    }
                }
                if (face >= 0)
                    setHue(x, y, FACE_HUE[face] + t * 4);
            }
    }

    void Effects::gameOfLife(unsigned long t)
    {
        static bool life[W][H];
        static unsigned long last = 0;
        static int stale = 0;
        bool reseed = first;
        if (!first && t - last < 250)
            return;
        last = t;
        if (!reseed)
        {
            bool next[W][H];
            int alive = 0, changed = 0;
            for (int x = 0; x < W; ++x)
                for (int y = 0; y < H; ++y)
                {
                    int n = 0;
                    for (int dx = -1; dx <= 1; ++dx)
                        for (int dy = -1; dy <= 1; ++dy)
                            if ((dx || dy) && life[(x + dx + W) % W][(y + dy + H) % H])
                                ++n;
                    next[x][y] = life[x][y] ? (n == 2 || n == 3) : n == 3;
                    alive += next[x][y];
                    changed += next[x][y] != life[x][y];
                }
            memcpy(life, next, sizeof(life));
            stale = changed < 3 ? stale + 1 : 0;
            reseed = alive < 4 || stale > 8;
        }
        if (reseed)
        {
            for (int x = 0; x < W; ++x)
                for (int y = 0; y < H; ++y)
                    life[x][y] = random(100) < 35;
            stale = 0;
        }
        clear();
        for (int x = 0; x < W; ++x)
            for (int y = 0; y < H; ++y)
                if (life[x][y])
                    setHue(x, y, x * 4000 + y * 2500 + t * 5);
    }

    void Effects::ripples(unsigned long t)
    {
        static float cx[3], cy[3];
        static unsigned long born[3];
        for (int i = 0; i < 3; ++i)
            if (first || (t >= born[i] && t - born[i] > 2400))
            {
                cx[i] = random(W);
                cy[i] = random(H);
                born[i] = t + (first ? i * 800 : 0);
            }
        clear();
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < W; ++x)
            {
                float v = 0;
                for (int i = 0; i < 3; ++i)
                {
                    if (t < born[i])
                        continue;
                    float r = (t - born[i]) / 250.0f;
                    float d = sqrtf((x - cx[i]) * (x - cx[i]) + (y - cy[i]) * (y - cy[i]));
                    float ring = 1.0f - fabsf(d - r);
                    if (ring > 0)
                        v += ring * (1.0f - r / 10.0f);
                }
                if (v > 0)
                    set(x, y, 0, (uint8_t)(120 * fminf(v, 1)), (uint8_t)(255 * fminf(v, 1)));
            }
    }

    void Effects::starfield(unsigned long t)
    {
        static float sx[24], sy[24], sz[24];
        static unsigned long last = 0;
        if (first)
        {
            for (int i = 0; i < 24; ++i)
            {
                sx[i] = random(-100, 100) / 20.0f;
                sy[i] = random(-100, 100) / 20.0f;
                sz[i] = random(10, 100) / 10.0f;
            }
            last = t;
        }
        if (!first && t - last < 16)
            return;
        last = t;
        clear();
        for (int i = 0; i < 24; ++i)
        {
            sz[i] -= 0.08f;
            if (sz[i] < 0.3f)
            {
                sx[i] = random(-100, 100) / 20.0f;
                sy[i] = random(-100, 100) / 20.0f;
                sz[i] = 10;
            }
            int x = (int)roundf(5.5f + sx[i] / sz[i] * 4), y = (int)roundf(5 + sy[i] / sz[i] * 4);
            uint8_t v = (uint8_t)fminf(255, 2550 / (sz[i] * 10));
            set(x, y, v, v, v);
        }
    }

    void Effects::heart(unsigned long t)
    {
        // 12 x 9, centred on the 12 x 11 matrix
        static const char *const SHAPE[] = {
            ".XXX....XXX.",
            "XXXXX..XXXXX",
            "XXXXXXXXXXXX",
            "XXXXXXXXXXXX",
            ".XXXXXXXXXX.",
            "..XXXXXXXX..",
            "...XXXXXX...",
            "....XXXX....",
            ".....XX.....",
        };
        float phase = (t % 1200) / 1200.0f; // two quick beats, then a pause
        float beat = expf(-powf((phase - 0.1f) * 18, 2)) + 0.7f * expf(-powf((phase - 0.3f) * 18, 2));
        uint8_t v = 60 + (uint8_t)(195 * (beat > 1.0f ? 1.0f : beat));
        clear();
        for (int y = 0; y < 9; ++y)
            for (int x = 0; x < W; ++x)
                if (SHAPE[y][x] == 'X')
                    set(x, y + 1, v, 0, v / 8);
    }

    // Four slots, each shows a random word for 4 s (fading in and out), started 1 s apart.
    void Effects::words(unsigned long t)
    {
        const uint8_t SLOTS = 4;
        const unsigned long LIFE = 4000, FADE = 700, STAGGER = LIFE / SLOTS;
        static uint8_t word[SLOTS];
        static uint32_t color[SLOTS];
        static long cycle[SLOTS];
        if (first)
            for (uint8_t i = 0; i < SLOTS; ++i)
                cycle[i] = -1;
        clear();
        for (uint8_t i = 0; i < SLOTS; ++i)
        {
            unsigned long local = t + i * STAGGER;
            long c = local / LIFE;
            unsigned long phase = local % LIFE;
            if (c != cycle[i]) // pick a new word that is not shown right now
            {
                cycle[i] = c;
                uint8_t w;
                bool used;
                uint8_t tries = 0;
                do
                {
                    w = random(0, swiss::DOT_1);
                    used = false;
                    for (uint8_t k = 0; k < SLOTS; ++k)
                        if (k != i && cycle[k] >= 0 && word[k] == w)
                            used = true;
                } while (used && ++tries < 50);
                word[i] = w;
                if (settings.randomColors)
                {
                    setHue(0, 0, random(0, 65536));
                    color[i] = px[0][0];
                    px[0][0] = 0;
                }
                else
                    color[i] = settings.color();
            }
            float level = 1.0f;
            if (phase < FADE)
                level = (float)phase / FADE;
            else if (phase > LIFE - FADE)
                level = (float)(LIFE - phase) / FADE;
            uint8_t r = ((color[i] >> 16) & 0xFF) * level, g = ((color[i] >> 8) & 0xFF) * level, b = (color[i] & 0xFF) * level;
            const swiss::WordPosition &pos = swiss::POSITIONS[word[i]];
            for (uint8_t k = 0; k < pos.len; ++k)
                set(pos.col + k, pos.row, r, g, b);
        }
    }

    void Effects::scrollText(unsigned long t)
    {
        const int top = 3; // glyph rows 3-9, umlaut dots in row 1
        clear();
        if (glyphCount == 0)
            return;
        int offset = (int)((t / TEXT_STEP_MS) % (textColumns + W)) - W;
        for (int x = 0; x < W; ++x)
        {
            int col = x + offset;
            if (col < 0 || col >= textColumns)
                continue;
            // find the glyph of this column
            int g = 0, c = col;
            while (g < glyphCount && c >= glyphs[g].width + 1)
                c -= glyphs[g++].width + 1;
            if (g >= glyphCount || c >= glyphs[g].width)
                continue; // gap between letters
            const Glyph &gl = glyphs[g];
            uint16_t hue = col * 1500 + t * 10;
            for (int r = 0; r < 7; ++r)
                if (gl.cols[c] & (1 << r))
                {
                    if (gl.heart)
                        set(x, top + r, 255, 0, 40);
                    else
                        setHue(x, top + r, hue);
                }
            if (gl.umlaut && (c == 1 || c == 3))
                setHue(x, top - 2, hue);
        }
    }
}
