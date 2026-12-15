#include "NaruHutMode.h"

NaruHutMode::NaruHutMode() : NpcInteriorMode(Resident::Naru) {}

void NaruHutMode::DrawBuildingDetails(HDC dc) const
{
    Fill(dc, 424, 124, 1180, 132, RGB(77, 55, 41));
    for (int rod = 0; rod < 7; ++rod)
    {
        const int x = 468 + rod * 42;
        Line(dc, x, 122, x + 19, 243, RGB(127, 82, 48), 4);
        Line(dc, x + 2, 145, x + 21, 245, RGB(202, 160, 99), 1);
        Pixel(dc, x + 15, 238, 4, RGB(231, 205, 150));
    }
    Frame(dc, 459, 108, 764, 265, RGB(227, 183, 120), 4);
    Fill(dc, 468, 117, 755, 256, RGB(63, 111, 112));
    for (int i = 0; i < 6; ++i)
    {
        Line(dc, 478, 134 + i * 20, 742, 134 + i * 20, RGB(108, 158, 150), 1);
        Pixel(dc, 512 + i * 31, 145 + (i % 3) * 26, 8, RGB(223, 192, 132));
    }
    RECT mapTitle{ 485, 120, 740, 151 };
    Text(dc, L"강의 물길과 낚시 포인트", mapTitle, 14, FW_BOLD,
        RGB(255, 224, 167), DT_SINGLELINE | DT_VCENTER | DT_CENTER);
    Line(dc, 505, 190, 713, 163, RGB(223, 194, 130), 4);
    Line(dc, 713, 163, 691, 233, RGB(223, 194, 130), 4);
    Pixel(dc, 695, 228, 12, RGB(244, 197, 97));

    Fill(dc, 788, 282, 1127, 303, RGB(69, 48, 37));
    Fill(dc, 802, 298, 1115, 320, RGB(148, 94, 55));
    for (int basket = 0; basket < 3; ++basket)
    {
        const int x = 818 + basket * 92;
        Fill(dc, x, 302, x + 70, 350, RGB(128, 84, 50));
        Frame(dc, x, 302, x + 70, 350, RGB(216, 169, 105), 2);
        for (int slat = 0; slat < 4; ++slat)
            Line(dc, x + 12 + slat * 15, 304, x + 12 + slat * 15, 346, RGB(170, 121, 72), 2);
    }
    EllipseFill(dc, 416, 328, 478, 390, RGB(79, 129, 115), RGB(224, 190, 129));
    for (int net = 0; net < 5; ++net)
    {
        Line(dc, 420, 338 + net * 10, 473, 338 + net * 10, RGB(221, 201, 151), 1);
        Line(dc, 424 + net * 10, 334, 424 + net * 10, 386, RGB(221, 201, 151), 1);
    }
    Fill(dc, 219, 390, 530, 421, RGB(78, 54, 38));
    Fill(dc, 229, 374, 520, 397, RGB(178, 127, 74));
    Frame(dc, 226, 371, 524, 423, RGB(227, 182, 120), 2);
    Pixel(dc, 268, 380, 14, RGB(75, 145, 157));
    Pixel(dc, 346, 378, 12, RGB(221, 177, 92));
    Pixel(dc, 430, 382, 13, RGB(111, 154, 132));
}

bool NaruHutMode::IsBlockedByFurniture(int x, int y) const
{
    return (x > 200 && x < 548 && y > 368 && y < 440) ||
        (x > 785 && x < 1138 && y > 285 && y < 366);
}
