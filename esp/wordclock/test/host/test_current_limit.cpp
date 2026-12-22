// Host test for the LED current limit: g++ -std=c++17 -I../../src test_current_limit.cpp && ./a.out
#include <cstdio>
#include <cstdlib>
#include "CurrentLimit.h"
#include "SwissTime.h"

static const uint16_t N = 132;
static int failures = 0;

static void check(bool ok, const char *what)
{
    if (!ok)
    {
        printf("FAILED: %s\n", what);
        ++failures;
    }
}

static uint32_t limited(uint32_t *px, uint32_t maxMa)
{
    uint16_t f = current::factorFor(px, N, maxMa);
    for (uint16_t i = 0; i < N; ++i)
        px[i] = current::dim(px[i], f);
    return current::milliamps(px, N);
}

int main()
{
    uint32_t px[N];
    const uint32_t limits[] = {200, 400, 1000};

    for (uint32_t maxMa : limits)
    {
        for (uint32_t &p : px) p = 0xFFFFFF;
        check(limited(px, maxMa) <= maxMa, "all LEDs full white");

        for (int run = 0; run < 20000; ++run)
        {
            int lit = rand() % (N + 1);
            for (int i = 0; i < N; ++i)
                px[i] = i < lit ? ((uint32_t)(rand() & 0xFF) << 16) | ((rand() & 0xFF) << 8) | (rand() & 0xFF) : 0;
            check(limited(px, maxMa) <= maxMa, "random frame");
        }
    }

    for (uint32_t &p : px) p = 0;
    px[5] = 0x123456;
    check(current::factorFor(px, N, 400) == 256, "small frames are not dimmed");
    check(current::factorFor(px, N, 100) == 0, "limit below the idle current turns the LEDs off");

    // Default colour at the default brightness (see Settings.h), every minute of the day.
    const struct { uint32_t maxMa; uint32_t percent; } defaults[] = {{400, 20}, {1000, 60}};
    for (const auto &d : defaults)
    {
        uint32_t color = ((255 * d.percent / 100) << 16) | ((214 * d.percent / 100) << 8) | (170 * d.percent / 100);
        int lo = 256;
        for (int m = 0; m < 1440; ++m)
        {
            for (uint32_t &p : px) p = 0;
            swiss::Phrase phrase = swiss::phraseFor(m / 60, m % 60, true);
            int n = 0;
            for (int w = 0; w < phrase.count; ++w)
                for (int i = 0; i < swiss::POSITIONS[phrase.words[w]].len; ++i)
                    px[n++] = color;
            int f = current::factorFor(px, N, d.maxMa);
            lo = f < lo ? f : lo;
            check(limited(px, d.maxMa) <= d.maxMa, "clock frame");
        }
        check(lo >= 250, "default brightness is hardly ever dimmed, so all times look equally bright");
        printf("Clock at %u %% and %u mA: dimmed to %d %% at worst\n", (unsigned)d.percent, (unsigned)d.maxMa, lo * 100 / 256);
    }
    printf(failures ? "%d failures\n" : "OK\n", failures);
    return failures != 0;
}
