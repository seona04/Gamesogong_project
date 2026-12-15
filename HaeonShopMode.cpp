#include "HaeonShopMode.h"

HaeonShopMode::HaeonShopMode() : NpcInteriorMode(Resident::Haeon) {}

void HaeonShopMode::DrawBuildingDetails(HDC dc) const
{
    Fill(dc, 458, 116, 1120, 125, RGB(77, 52, 39));
    Fill(dc, 482, 132, 1110, 256, RGB(76, 55, 42));
    for (int shelf = 0; shelf < 3; ++shelf)
    {
        const int y = 160 + shelf * 44;
        Fill(dc, 482, y + 28, 1110, y + 35, RGB(178, 130, 79));
        Line(dc, 483, y + 26, 1109, y + 26, RGB(232, 190, 120), 2);
        for (int jar = 0; jar < 8; ++jar)
        {
            const int x = 498 + jar * 75;
            Fill(dc, x, y, x + 34, y + 25, jar % 2 ? RGB(142, 161, 135) : RGB(192, 142, 86));
            Frame(dc, x, y, x + 34, y + 25, RGB(227, 190, 132), 1);
            Line(dc, x + 5, y + 6, x + 29, y + 6, RGB(234, 212, 160), 2);
        }
    }
    RoundBox(dc, RECT{ 512, 81, 1038, 124 }, RGB(68, 47, 37), RGB(231, 189, 122), 7, 2);
    RECT sign{ 520, 86, 1030, 119 };
    Text(dc, L"오늘 들어온 물고기 · 해온의 어물전", sign, 15, FW_BOLD,
        RGB(255, 227, 174), DT_SINGLELINE | DT_VCENTER | DT_CENTER);

    Fill(dc, 632, 445, 1112, 503, RGB(76, 49, 36));
    Fill(dc, 645, 423, 1101, 467, RGB(167, 108, 65));
    Fill(dc, 651, 429, 1095, 440, RGB(218, 170, 103));
    Frame(dc, 640, 418, 1106, 505, RGB(232, 187, 119), 3);
    for (int panel = 0; panel < 5; ++panel)
        Frame(dc, 660 + panel * 84, 470, 728 + panel * 84, 494, RGB(118, 76, 51), 2);

    for (int bin = 0; bin < 4; ++bin)
    {
        const int x = 672 + bin * 105;
        Fill(dc, x, 390, x + 85, 420, RGB(69, 114, 115));
        Frame(dc, x, 390, x + 85, 420, RGB(227, 187, 121), 2);
        for (int fish = 0; fish < 3; ++fish)
        {
            const int fx = x + 12 + fish * 22;
            EllipseFill(dc, fx, 397 + fish % 2 * 6, fx + 17, 407 + fish % 2 * 6,
                fish % 2 ? RGB(200, 149, 86) : RGB(166, 200, 185), RGB(55, 82, 78));
            Pixel(dc, fx + 12, 399 + fish % 2 * 6, 2, RGB(43, 50, 45));
        }
    }
    Fill(dc, 274, 353, 425, 414, RGB(116, 78, 48));
    Frame(dc, 268, 347, 431, 420, RGB(225, 177, 110), 3);
    for (int slat = 0; slat < 5; ++slat)
        Line(dc, 281 + slat * 29, 352, 281 + slat * 29, 414, RGB(170, 118, 70), 2);
    Fill(dc, 305, 337, 393, 350, RGB(201, 159, 93));
    EllipseFill(dc, 309, 321, 389, 343, RGB(216, 178, 117), RGB(112, 75, 48));
}

bool HaeonShopMode::IsBlockedByFurniture(int x, int y) const
{
    return (x > 620 && x < 1120 && y > 416 && y < 512) ||
        (x > 260 && x < 440 && y > 346 && y < 425);
}
