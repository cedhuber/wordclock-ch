#ifndef SWISS_TIME_H
#define SWISS_TIME_H

// Swiss German time-to-words logic and letter layout.
// Pure C++ without Arduino dependencies, so it can be unit-tested on a PC.

#include <stdint.h>

namespace swiss
{
    // Letter grid, 12 x 11, row 0 = top. Must match the printed faceplate.
    static const char *const GRID[11] = {
        "ESKISCHYPRNQ",
        "FÜFNZÄHOLKXB",
        "QVIERTELUGSY",
        "ZWÄNZGPKTRMO",
        "VORXABQHALBI",
        "EISZWÖIKDRÜN",
        "VIERIWFÜFINS",
        "SÄCHSIZSIBNI",
        "ACHTIBNÜNIRO",
        "ZÄHNIQELFIGT",
        "ZWÖLFIX····P",
    };

    enum Word : uint8_t
    {
        ES,
        ISCH,
        FUEF,
        ZAEH,
        VIERTEL,
        ZWAENZG,
        VOR,
        AB,
        HALBI,
        HOUR_1,
        HOUR_2,
        HOUR_3,
        HOUR_4,
        HOUR_5,
        HOUR_6,
        HOUR_7,
        HOUR_8,
        HOUR_9,
        HOUR_10,
        HOUR_11,
        HOUR_12,
        DOT_1,
        DOT_2,
        DOT_3,
        DOT_4,
        WORD_COUNT
    };

    struct WordPosition
    {
        uint8_t row;
        uint8_t col;
        uint8_t len;
    };

    // Position of every word in GRID, indexed by Word.
    static const WordPosition POSITIONS[WORD_COUNT] = {
        {0, 0, 2},  // ES
        {0, 3, 4},  // ISCH
        {1, 0, 3},  // FÜF
        {1, 4, 3},  // ZÄH
        {2, 1, 7},  // VIERTEL
        {3, 0, 6},  // ZWÄNZG
        {4, 0, 3},  // VOR
        {4, 4, 2},  // AB
        {4, 7, 5},  // HALBI
        {5, 0, 3},  // EIS
        {5, 3, 4},  // ZWÖI
        {5, 8, 3},  // DRÜ
        {6, 0, 5},  // VIERI
        {6, 6, 4},  // FÜFI
        {7, 0, 6},  // SÄCHSI
        {7, 7, 5},  // SIBNI
        {8, 0, 5},  // ACHTI
        {8, 6, 4},  // NÜNI
        {9, 0, 5},  // ZÄHNI
        {9, 6, 4},  // ELFI
        {10, 0, 6}, // ZWÖLFI
        {10, 7, 1}, // dot 1
        {10, 8, 1}, // dot 2
        {10, 9, 1}, // dot 3
        {10, 10, 1},// dot 4
    };

    struct Phrase
    {
        Word words[10];
        uint8_t count;

        void add(Word w) { words[count++] = w; }
    };

    // hour24: 0-23, minute: 0-59.
    // showDots: light 1-4 dots for the minutes between the 5-minute steps.
    inline Phrase phraseFor(int hour24, int minute, bool showDots = true)
    {
        Phrase p;
        p.count = 0;
        p.add(ES);
        p.add(ISCH);

        int step = (minute / 5) * 5;
        int hour = hour24 % 12;

        switch (step)
        {
        case 5:  p.add(FUEF); p.add(AB); break;
        case 10: p.add(ZAEH); p.add(AB); break;
        case 15: p.add(VIERTEL); p.add(AB); break;
        case 20: p.add(ZWAENZG); p.add(AB); break;
        case 25: p.add(FUEF); p.add(VOR); p.add(HALBI); break;
        case 30: p.add(HALBI); break;
        case 35: p.add(FUEF); p.add(AB); p.add(HALBI); break;
        case 40: p.add(ZWAENZG); p.add(VOR); break;
        case 45: p.add(VIERTEL); p.add(VOR); break;
        case 50: p.add(ZAEH); p.add(VOR); break;
        case 55: p.add(FUEF); p.add(VOR); break;
        default: break;
        }

        // From :25 on the clock refers to the next hour ("halbi drü" = 2:30).
        if (step >= 25)
            hour = (hour + 1) % 12;
        p.add(static_cast<Word>(HOUR_1 + (hour == 0 ? 11 : hour - 1)));

        if (showDots)
        {
            for (int i = 0; i < minute % 5; ++i)
                p.add(static_cast<Word>(DOT_1 + i));
        }
        return p;
    }
}

#endif
