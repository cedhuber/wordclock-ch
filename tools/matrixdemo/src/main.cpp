// Animation demo for the 12 x 11 word clock matrix (johniak wiring, zigzag).
// Not part of the clock firmware. Brightness is kept low for USB power.
//
// Effects, ~12 s each, in a loop:
//   rainbow, rotating 3D cube, plasma, matrix rain, starfield, fire,
//   game of life, ripples, beating heart

#include <Arduino.h>
#include <Adafruit_NeoPixel.h>
#if defined(ESP8266)
#include <ESP8266WiFi.h>
#else
#include <WiFi.h>
#endif
#include <math.h>
#include <string.h>

#ifndef LED_PIN
#define LED_PIN 2 // NodeMCU D4
#endif

const uint8_t W = 12, H = 11;
const uint16_t NUM_LEDS = W * H;
const uint8_t MAX_LEVEL = 28;           // global brightness cap (0-255), safe on USB
const unsigned long EFFECT_MS = 12000;

#if defined(ESP8266)
// On the ESP8266 the LED data is sent by the UART1 hardware (always GPIO2 = D4).
// Unlike bit-banging, interrupts can't disturb the timing, so no random flashes.
#include <NeoPixelBus.h>
class Strip
{
public:
    Strip() : bus(NUM_LEDS) {}
    void begin() { bus.Begin(); }
    void clear() { bus.ClearTo(RgbColor(0)); }
    void show() { bus.Show(); }
    void setPixelColor(uint16_t i, uint8_t r, uint8_t g, uint8_t b) { bus.SetPixelColor(i, RgbColor(r, g, b)); }
    uint32_t ColorHSV(uint16_t h, uint8_t s = 255, uint8_t v = 255) { return Adafruit_NeoPixel::ColorHSV(h, s, v); }

private:
    NeoPixelBus<NeoGrbFeature, NeoEsp8266Uart1800KbpsMethod> bus;
};
Strip strip;
#else
Adafruit_NeoPixel strip(NUM_LEDS, LED_PIN, NEO_GRB + NEO_KHZ800);
#endif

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


// ---------- 3D cube ----------

// Solid cube: each visible face gets its own colour, which reads much better
// than a wireframe on a 12 x 11 matrix.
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

void cube(unsigned long t)
{
    static const int8_t V[8][3] = {{-1, -1, -1}, {1, -1, -1}, {1, 1, -1}, {-1, 1, -1},
                                   {-1, -1, 1},  {1, -1, 1},  {1, 1, 1},  {-1, 1, 1}};
    static const uint8_t F[6][4] = {{0, 1, 2, 3}, {4, 5, 6, 7}, {0, 1, 5, 4},
                                    {3, 2, 6, 7}, {0, 3, 7, 4}, {1, 2, 6, 5}};
    static const uint16_t FACE_HUE[6] = {0, 10923, 21845, 32768, 43690, 54613};
    float a = t * 0.0009f, b = t * 0.0013f;
    float px[8], py[8], pz[8];
    for (int i = 0; i < 8; ++i)
    {
        float x = V[i][0], y = V[i][1], z = V[i][2];
        float y1 = y * cosf(a) - z * sinf(a), z1 = y * sinf(a) + z * cosf(a);   // rotate X
        float x2 = x * cosf(b) + z1 * sinf(b), z2 = -x * sinf(b) + z1 * cosf(b); // rotate Y
        float f = 8.0f / (z2 + 6.0f);                                           // perspective
        px[i] = 5.5f + x2 * f * 2.6f;
        py[i] = 5.0f + y1 * f * 2.6f;
        pz[i] = z2;
    }
    strip.clear();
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
                    qx[k] = px[F[f][k]];
                    qy[k] = py[F[f][k]];
                    depth += pz[F[f][k]];
                }
                if (depth < best && insideQuad(qx, qy, x, y))
                {
                    best = depth;
                    face = f;
                }
            }
            if (face >= 0)
                setHue(x, y, FACE_HUE[face] + t * 4, 255);
        }
}

// ---------- game of life ----------

bool life[W][H];

void seedLife()
{
    for (int x = 0; x < W; ++x)
        for (int y = 0; y < H; ++y)
            life[x][y] = random(100) < 35;
}

void gameOfLife(unsigned long t)
{
    static unsigned long last = 0;
    static int stale = 0;
    if (t < 20) { seedLife(); stale = 0; }
    if (t - last < 250 && t >= 20)
        return;
    last = t;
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
    if (alive < 4 || stale > 8)
        seedLife();
    strip.clear();
    for (int x = 0; x < W; ++x)
        for (int y = 0; y < H; ++y)
            if (life[x][y])
                setHue(x, y, (x * 4000 + y * 2500 + t * 5));
}

// ---------- ripples ----------

void ripples(unsigned long t)
{
    static float cx[3], cy[3];
    static unsigned long born[3];
    for (int i = 0; i < 3; ++i)
        if (t < 20 || (t >= born[i] && t - born[i] > 2400))
        {
            cx[i] = random(W);
            cy[i] = random(H);
            born[i] = t + i * 800;
        }
    strip.clear();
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

// ---------- starfield ----------

void starfield(unsigned long t)
{
    static float sx[24], sy[24], sz[24];
    static bool init = false;
    if (!init || t < 20)
    {
        for (int i = 0; i < 24; ++i)
        {
            sx[i] = random(-100, 100) / 20.0f;
            sy[i] = random(-100, 100) / 20.0f;
            sz[i] = random(10, 100) / 10.0f;
        }
        init = true;
    }
    strip.clear();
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

void heart(unsigned long t)
{
    // 12 x 9, symmetric around the middle of the 12 x 11 matrix
    static const char *SHAPE[] = {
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
    // beat: two quick pulses, then a pause
    float phase = (t % 1200) / 1200.0f;
    float beat = expf(-powf((phase - 0.1f) * 18, 2)) + 0.7f * expf(-powf((phase - 0.3f) * 18, 2));
    uint8_t v = 60 + (uint8_t)(195 * (beat > 1.0f ? 1.0f : beat));
    strip.clear();
    for (int y = 0; y < 9; ++y)
        for (int x = 0; x < 12; ++x)
            if (SHAPE[y][x] == 'X')
                set(x, y + 1, v, 0, v / 8);
}

typedef void (*Effect)(unsigned long);
Effect effects[] = {rainbow, cube, plasma, matrixRain, starfield, fire, gameOfLife, ripples, heart};
const char *names[] = {"rainbow", "3D cube", "plasma", "matrix rain", "starfield", "fire", "game of life", "ripples", "heart"};
const int EFFECT_COUNT = sizeof(effects) / sizeof(effects[0]);

void setup()
{
    // The demo needs no WiFi. On the ESP8266 the WiFi interrupts disturb the LED timing (flicker).
    WiFi.mode(WIFI_OFF);
#if defined(ESP8266)
    WiFi.forceSleepBegin();
#endif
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
