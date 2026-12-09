// Animation demo for the 12 x 11 word clock matrix (johniak wiring, zigzag).
// Not part of the clock firmware. Brightness is kept low for USB power.
//
// Effects, ~12 s each, in a loop:
//   rainbow, plasma, matrix rain, fire, scrolling text, beating heart

#include <Arduino.h>
#include <Adafruit_NeoPixel.h>
#include <math.h>

#ifndef LED_PIN
#define LED_PIN 2 // NodeMCU D4
#endif

const uint8_t W = 12, H = 11;
const uint16_t NUM_LEDS = W * H;
const uint8_t MAX_LEVEL = 28;           // global brightness cap (0-255), safe on USB
const unsigned long EFFECT_MS = 12000;
const char *TEXT = "GRÜEZI * SCHWIIZER WORTUHR * ";

Adafruit_NeoPixel strip(NUM_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);

// Same mapping as ClockDisplayHAL: (0,0) is top left, strip starts bottom right.
uint16_t xy(uint8_t x, uint8_t y)
{
    if (y % 2 == 0)
        return NUM_LEDS - y * W - (x + 1);
    return NUM_LEDS - (y + 1) * W + x;
}

void set(int x, int y, uint8_t r, uint8_t g, uint8_t b)
{
    if (x < 0 || y < 0 || x >= W || y >= H)
        return;
    strip.setPixelColor(xy(x, y), r * MAX_LEVEL / 255, g * MAX_LEVEL / 255, b * MAX_LEVEL / 255);
}

void setHue(int x, int y, uint16_t hue, uint8_t val = 255)
{
    uint32_t c = strip.ColorHSV(hue, 255, val);
    set(x, y, (c >> 16) & 0xFF, (c >> 8) & 0xFF, c & 0xFF);
}

// ---------- effects ----------

void rainbow(unsigned long t)
{
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x)
            setHue(x, y, (x + y) * 3000 + t * 20);
}

void plasma(unsigned long t)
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

uint8_t rainHead[W];
uint8_t rainSpeed[W];
uint8_t rainBuf[W][H];

void matrixRain(unsigned long t)
{
    static unsigned long last = 0;
    if (t - last < 60)
        return;
    last = t;
    for (int x = 0; x < W; ++x)
    {
        for (int y = 0; y < H; ++y)
            rainBuf[x][y] = rainBuf[x][y] * 3 / 4; // fade trail
        if (rainSpeed[x] == 0)
        {
            if (random(12) == 0)
            {
                rainSpeed[x] = random(1, 3);
                rainHead[x] = 0;
            }
            continue;
        }
        if ((t / 60) % rainSpeed[x] == 0)
        {
            if (rainHead[x] < H)
                rainBuf[x][rainHead[x]] = 255;
            if (++rainHead[x] > H + 3)
                rainSpeed[x] = 0;
        }
    }
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x)
        {
            uint8_t v = rainBuf[x][y];
            bool head = rainSpeed[x] && rainHead[x] == y + 1;
            set(x, y, head ? 180 : 0, v, head ? 180 : 0);
        }
}

uint8_t heat[W][H];

void fire(unsigned long t)
{
    static unsigned long last = 0;
    if (t - last < 50)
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
            uint8_t h = heat[x][y];
            int r = h * 3 > 255 ? 255 : h * 3, g = h > 85 ? ((h - 85) * 3 > 255 ? 255 : (h - 85) * 3) : 0, b = h > 170 ? (h - 170) * 3 : 0;
            set(x, y, r, g, b);
        }
}

// 5x7 font, one byte per column, bit 0 = top row
const uint8_t FONT[][5] = {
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
const uint8_t HEART_GLYPH[5] = {0x06, 0x0F, 0x1E, 0x0F, 0x06};
const uint8_t SPACE_GLYPH[5] = {0, 0, 0, 0, 0};

struct Glyph
{
    const uint8_t *cols;
    bool umlaut;
    bool heart;
};

// Decodes TEXT (UTF-8) into glyphs: A-Z, Ä Ö Ü, '*' = heart, everything else = space.
int decode(Glyph *out, int maxGlyphs)
{
    int n = 0;
    for (const unsigned char *p = (const unsigned char *)TEXT; *p && n < maxGlyphs; ++p)
    {
        Glyph g = {SPACE_GLYPH, false, false};
        if (*p >= 'A' && *p <= 'Z')
            g.cols = FONT[*p - 'A'];
        else if (*p == '*')
            g = {HEART_GLYPH, false, true};
        else if (*p == 0xC3 && p[1])
        {
            ++p;
            char base = *p == 0x84 ? 'A' : *p == 0x96 ? 'O' : *p == 0x9C ? 'U' : 0;
            if (base)
                g = {FONT[base - 'A'], true, false};
        }
        out[n++] = g;
    }
    return n;
}

void scrollText(unsigned long t)
{
    static Glyph glyphs[64];
    static int count = decode(glyphs, 64);
    const int top = 3; // glyph rows 3-9, umlaut dots in row 1
    int total = count * 6;
    int offset = (t / 110) % (total + W) - W;
    strip.clear();
    for (int x = 0; x < W; ++x)
    {
        int col = x + offset;
        if (col < 0 || col >= total || col % 6 == 5)
            continue;
        const Glyph &g = glyphs[col / 6];
        int c = col % 6;
        uint16_t hue = (col * 1500 + t * 10);
        for (int r = 0; r < 7; ++r)
            if (g.cols[c] & (1 << r))
            {
                if (g.heart)
                    set(x, top + r, 255, 0, 40);
                else
                    setHue(x, top + r, hue);
            }
        if (g.umlaut && (c == 1 || c == 3))
            setHue(x, top - 2, hue);
    }
}

void heart(unsigned long t)
{
    static const char *SHAPE[] = {
        "..XX...XX...",
        ".XXXX.XXXX..",
        "XXXXXXXXXXX.",
        "XXXXXXXXXXX.",
        ".XXXXXXXXX..",
        "..XXXXXXX...",
        "...XXXXX....",
        "....XXX.....",
        ".....X......",
    };
    // beat: two quick pulses, then a pause
    float phase = (t % 1200) / 1200.0f;
    float beat = expf(-powf((phase - 0.1f) * 18, 2)) + 0.7f * expf(-powf((phase - 0.3f) * 18, 2));
    uint8_t v = 60 + (uint8_t)(195 * (beat > 1.0f ? 1.0f : beat));
    strip.clear();
    for (int y = 0; y < 9; ++y)
        for (int x = 0; x < 11; ++x)
            if (SHAPE[y][x] == 'X')
                set(x + 1, y + 1, v, 0, v / 8);
}

typedef void (*Effect)(unsigned long);
Effect effects[] = {rainbow, plasma, matrixRain, fire, scrollText, heart};
const char *names[] = {"rainbow", "plasma", "matrix rain", "fire", "scrolling text", "heart"};
const int EFFECT_COUNT = sizeof(effects) / sizeof(effects[0]);

void setup()
{
    Serial.begin(115200);
    strip.begin();
    strip.clear();
    strip.show();
    randomSeed(analogRead(A0));
}

void loop()
{
    static int current = -1;
    static unsigned long start = 0;
    unsigned long now = millis();
    if (current < 0 || now - start > EFFECT_MS)
    {
        current = (current + 1) % EFFECT_COUNT;
        start = now;
        strip.clear();
        Serial.printf("Effect: %s\n", names[current]);
    }
    effects[current](now - start);
    strip.show();
    delay(16);
}
