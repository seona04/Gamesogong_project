#include "DalsuHouseMode.h"

DalsuHouseMode::DalsuHouseMode() : NpcInteriorMode(Resident::Dalsu) {}

void DalsuHouseMode::DrawBuildingDetails(HDC dc) const
{
    Fill(dc, 433, 115, 1169, 132, RGB(60, 48, 42));
    Fill(dc, 463, 141, 1160, 246, RGB(60, 67, 67));
    for (int chart = 0; chart < 3; ++chart)
    {
        const int x = 479 + chart * 213;
        Fill(dc, x, 153, x + 185, 232, chart == 1 ? RGB(77, 115, 128) : RGB(113, 90, 67));
        Frame(dc, x, 153, x + 185, 232, RGB(225, 185, 119), 3);
        Line(dc, x + 15, 207, x + 72, 169, RGB(199, 183, 139), 2);
        Line(dc, x + 72, 169, x + 112, 205, RGB(199, 183, 139), 2);
        Line(dc, x + 112, 205, x + 162, 174, RGB(199, 183, 139), 2);
        Pixel(dc, x + 48, 187, 8, RGB(246, 203, 115));
    }
    RECT chartCaption{ 490, 104, 1068, 136 };
    Text(dc, L"바람과 파도를 읽는 오래된 항해 지도", chartCaption, 15, FW_BOLD,
        RGB(255, 224, 166), DT_SINGLELINE | DT_VCENTER | DT_CENTER);

    Fill(dc, 626, 445, 1117, 508, RGB(62, 48, 39));
    Fill(dc, 641, 419, 1103, 469, RGB(118, 78, 49));
    Fill(dc, 649, 419, 1095, 431, RGB(204, 160, 98));
    Frame(dc, 637, 415, 1108, 511, RGB(213, 173, 115), 3);
    for (int drawer = 0; drawer < 4; ++drawer)
    {
        const int x = 658 + drawer * 108;
        Frame(dc, x, 475, x + 91, 500, RGB(158, 117, 77), 2);
        EllipseFill(dc, x + 40, 483, x + 48, 491, RGB(231, 195, 124), RGB(231, 195, 124));
    }
    for (int tool = 0; tool < 6; ++tool)
    {
        const int x = 680 + tool * 57;
        Line(dc, x, 404, x + 26, 375, RGB(200, 171, 124), 3);
        Fill(dc, x + 20, 369, x + 34, 378, RGB(81, 91, 87));
    }
    EllipseFill(dc, 507, 381, 582, 422, RGB(82, 115, 106), RGB(223, 184, 120));
    Fill(dc, 531, 369, 558, 386, RGB(218, 170, 90));
    Line(dc, 542, 371, 542, 351, RGB(73, 77, 70), 3);
    EllipseFill(dc, 535, 344, 549, 358, RGB(246, 208, 120), RGB(111, 83, 48));
    Fill(dc, 251, 371, 419, 416, RGB(81, 63, 47));
    Frame(dc, 246, 365, 425, 422, RGB(194, 157, 108), 3);
    for (int book = 0; book < 5; ++book)
        Fill(dc, 258 + book * 30, 377 + book % 2 * 7, 280 + book * 30, 410,
            book % 2 ? RGB(103, 129, 120) : RGB(157, 94, 70));
}

bool DalsuHouseMode::IsBlockedByFurniture(int x, int y) const
{
    return (x > 620 && x < 1125 && y > 414 && y < 516) ||
        (x > 240 && x < 430 && y > 361 && y < 428);
}
