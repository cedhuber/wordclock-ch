// Host test for the Swiss German time logic: g++ -std=c++17 -I../../src test_swiss_time.cpp && ./a.out
#include <cstdio>
#include <string>
#include <vector>
#include "SwissTime.h"

using namespace swiss;

static std::vector<std::string> splitUtf8(const char *s)
{
    std::vector<std::string> out;
    for (const unsigned char *p = (const unsigned char *)s; *p;)
    {
        int n = *p < 0x80 ? 1 : (*p >> 5) == 6 ? 2 : (*p >> 4) == 14 ? 3 : 4;
        out.emplace_back((const char *)p, n);
        p += n;
    }
    return out;
}

static const char *EXPECTED[WORD_COUNT] = {
    "ES", "ESCH", "FÜF", "ZÄH", "VIERTEL", "ZWÄNZG", "VOR", "AB", "HALBI",
    "EIS", "ZWÖI", "DRÜ", "VIERI", "FÜFI", "SÄCHSI", "SEBNI", "ACHTI", "NÜNI", "ZÄHNI", "ELFI", "ZWÖLFI",
    "·", "·", "·", "·"};

static std::string wordText(Word w)
{
    auto row = splitUtf8(GRID[POSITIONS[w].row]);
    std::string s;
    for (int i = 0; i < POSITIONS[w].len; ++i)
        s += row.at(POSITIONS[w].col + i);
    return s;
}

static std::string say(int h, int m)
{
    Phrase p = phraseFor(h, m);
    std::string s;
    for (int i = 0; i < p.count; ++i)
        s += (i ? " " : "") + wordText(p.words[i]);
    return s;
}

int main()
{
    int fail = 0;
    for (auto row : GRID)
        if (splitUtf8(row).size() != 12) { printf("row not 12 wide: %s\n", row); fail++; }
    for (int w = 0; w < WORD_COUNT; ++w)
        if (wordText((Word)w) != EXPECTED[w]) { printf("word %d is %s, expected %s\n", w, wordText((Word)w).c_str(), EXPECTED[w]); fail++; }

    struct { int h, m; const char *text; } cases[] = {
        {3, 0, "ES ESCH DRÜ"},
        {15, 0, "ES ESCH DRÜ"},
        {0, 0, "ES ESCH ZWÖLFI"},
        {12, 3, "ES ESCH ZWÖLFI · · ·"},
        {3, 5, "ES ESCH FÜF AB DRÜ"},
        {3, 10, "ES ESCH ZÄH AB DRÜ"},
        {3, 15, "ES ESCH VIERTEL AB DRÜ"},
        {3, 20, "ES ESCH ZWÄNZG AB DRÜ"},
        {3, 25, "ES ESCH FÜF VOR HALBI VIERI"},
        {3, 30, "ES ESCH HALBI VIERI"},
        {3, 35, "ES ESCH FÜF AB HALBI VIERI"},
        {3, 40, "ES ESCH ZWÄNZG VOR VIERI"},
        {3, 45, "ES ESCH VIERTEL VOR VIERI"},
        {3, 50, "ES ESCH ZÄH VOR VIERI"},
        {3, 59, "ES ESCH FÜF VOR VIERI · · · ·"},
        {11, 45, "ES ESCH VIERTEL VOR ZWÖLFI"},
        {23, 55, "ES ESCH FÜF VOR ZWÖLFI"},
        {12, 30, "ES ESCH HALBI EIS"},
    };
    for (auto &c : cases)
        if (say(c.h, c.m) != c.text) { printf("%02d:%02d -> '%s', expected '%s'\n", c.h, c.m, say(c.h, c.m).c_str(), c.text); fail++; }

    const char *SECRET_TEXT[SECRET_COUNT] = {"ECH", "HA", "DI", "GÄRN"};
    for (int i = 0; i < SECRET_COUNT; ++i)
    {
        auto row = splitUtf8(GRID[SECRET[i].row]);
        std::string t;
        for (int k = 0; k < SECRET[i].len; ++k)
            t += row.at(SECRET[i].col + k);
        if (t != SECRET_TEXT[i]) { printf("secret %d is %s\n", i, t.c_str()); fail++; }
    }

    printf(fail ? "%d FAILED\n" : "all tests passed\n", fail);
    return fail ? 1 : 0;
}
