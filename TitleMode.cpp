#include "TitleMode.h"

#include <algorithm>
#include <cmath>
#include <iterator>

namespace
{
    constexpr int kCanvasWidth = 1280;
    constexpr int kCanvasHeight = 720;

    COLORREF C(BYTE r, BYTE g, BYTE b) { return RGB(r, g, b); }

    void Fill(HDC dc, int left, int top, int right, int bottom, COLORREF color)
    {
        RECT rect{ left, top, right, bottom };
        SetDCBrushColor(dc, color);
        FillRect(dc, &rect, static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
    }

    void Frame(HDC dc, int left, int top, int right, int bottom, COLORREF color, int width = 1)
    {
        HPEN pen = nullptr;
        HGDIOBJ oldPen = nullptr;
        if (width == 1)
        {
            oldPen = SelectObject(dc, GetStockObject(DC_PEN));
            SetDCPenColor(dc, color);
        }
        else
        {
            pen = CreatePen(PS_SOLID, width, color);
            oldPen = SelectObject(dc, pen);
        }
        HGDIOBJ oldBrush = SelectObject(dc, GetStockObject(NULL_BRUSH));
        Rectangle(dc, left, top, right, bottom);
        SelectObject(dc, oldBrush);
        SelectObject(dc, oldPen);
        if (pen)
            DeleteObject(pen);
    }

    void Pixel(HDC dc, int x, int y, int size, COLORREF color)
    {
        Fill(dc, x, y, x + size, y + size, color);
    }

    void Line(HDC dc, int x1, int y1, int x2, int y2, COLORREF color, int width = 1)
    {
        HPEN pen = nullptr;
        HGDIOBJ old = nullptr;
        if (width == 1)
        {
            old = SelectObject(dc, GetStockObject(DC_PEN));
            SetDCPenColor(dc, color);
        }
        else
        {
            pen = CreatePen(PS_SOLID, width, color);
            old = SelectObject(dc, pen);
        }
        MoveToEx(dc, x1, y1, nullptr);
        LineTo(dc, x2, y2);
        SelectObject(dc, old);
        if (pen)
            DeleteObject(pen);
    }

    void EllipseFill(HDC dc, int left, int top, int right, int bottom, COLORREF color, COLORREF outline)
    {
        HGDIOBJ oldPen = SelectObject(dc, GetStockObject(DC_PEN));
        HGDIOBJ oldBrush = SelectObject(dc, GetStockObject(DC_BRUSH));
        SetDCPenColor(dc, outline);
        SetDCBrushColor(dc, color);
        Ellipse(dc, left, top, right, bottom);
        SelectObject(dc, oldBrush);
        SelectObject(dc, oldPen);
    }

    void Poly(HDC dc, const POINT* points, int count, COLORREF fill, COLORREF outline)
    {
        HGDIOBJ oldPen = SelectObject(dc, GetStockObject(DC_PEN));
        HGDIOBJ oldBrush = SelectObject(dc, GetStockObject(DC_BRUSH));
        SetDCPenColor(dc, outline);
        SetDCBrushColor(dc, fill);
        Polygon(dc, points, count);
        SelectObject(dc, oldBrush);
        SelectObject(dc, oldPen);
    }

    HFONT MakeFont(int height, int weight, const wchar_t* face = L"Malgun Gothic")
    {
        return CreateFontW(height, 0, 0, 0, weight, FALSE, FALSE, FALSE,
            HANGUL_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, face);
    }

    void Text(HDC dc, const wchar_t* value, RECT rect, int height, int weight,
        COLORREF color, UINT format, const wchar_t* face = L"Malgun Gothic")
    {
        HFONT font = MakeFont(height, weight, face);
        HGDIOBJ old = SelectObject(dc, font);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, color);
        DrawTextW(dc, value, -1, &rect, format | DT_NOPREFIX);
        SelectObject(dc, old);
        DeleteObject(font);
    }

    COLORREF Mix(COLORREF a, COLORREF b, float amount)
    {
        const auto mixChannel = [amount](int x, int y) -> BYTE
        {
            return static_cast<BYTE>(x + (y - x) * amount);
        };
        return RGB(mixChannel(GetRValue(a), GetRValue(b)),
            mixChannel(GetGValue(a), GetGValue(b)), mixChannel(GetBValue(a), GetBValue(b)));
    }

    void DrawCloud(HDC dc, int x, int y, int scale, COLORREF shadow, COLORREF light)
    {
        Fill(dc, x + 10 * scale, y + 10 * scale, x + 100 * scale, y + 35 * scale, shadow);
        Fill(dc, x + 24 * scale, y, x + 55 * scale, y + 30 * scale, light);
        Fill(dc, x + 46 * scale, y - 7 * scale, x + 78 * scale, y + 32 * scale, light);
        Fill(dc, x + 70 * scale, y + 6 * scale, x + 100 * scale, y + 33 * scale, light);
        Fill(dc, x + 12 * scale, y + 17 * scale, x + 96 * scale, y + 27 * scale, light);
        Fill(dc, x + 32 * scale, y + 32 * scale, x + 84 * scale, y + 37 * scale, shadow);
    }

    void DrawPine(HDC dc, int x, int ground, int scale, COLORREF foliage)
    {
        const int h = 102 * scale;
        Fill(dc, x + 13 * scale, ground - 23 * scale, x + 25 * scale, ground, C(94, 72, 51));
        POINT top[] = { {x + 19 * scale, ground - h}, {x - 4 * scale, ground - 57 * scale}, {x + 4 * scale, ground - 57 * scale},
            {x - 12 * scale, ground - 27 * scale}, {x + 7 * scale, ground - 32 * scale}, {x - 1 * scale, ground - 7 * scale},
            {x + 38 * scale, ground - 7 * scale}, {x + 29 * scale, ground - 32 * scale}, {x + 48 * scale, ground - 27 * scale},
            {x + 35 * scale, ground - 57 * scale}, {x + 43 * scale, ground - 57 * scale} };
        Poly(dc, top, static_cast<int>(std::size(top)), foliage, C(35, 75, 64));
        Pixel(dc, x + 9 * scale, ground - 70 * scale, 7 * scale, Mix(foliage, C(183, 205, 112), 0.35f));
        Pixel(dc, x + 2 * scale, ground - 40 * scale, 6 * scale, Mix(foliage, C(143, 185, 101), 0.35f));
        Pixel(dc, x + 27 * scale, ground - 48 * scale, 6 * scale, Mix(foliage, C(28, 96, 76), 0.34f));
    }

    void DrawRoundTree(HDC dc, int x, int ground, int scale)
    {
        Fill(dc, x + 19 * scale, ground - 38 * scale, x + 31 * scale, ground + 3 * scale, C(118, 78, 50));
        EllipseFill(dc, x - 4 * scale, ground - 81 * scale, x + 51 * scale, ground - 31 * scale, C(63, 133, 83), C(49, 102, 70));
        EllipseFill(dc, x + 12 * scale, ground - 96 * scale, x + 57 * scale, ground - 45 * scale, C(82, 155, 91), C(49, 102, 70));
        EllipseFill(dc, x - 19 * scale, ground - 61 * scale, x + 30 * scale, ground - 19 * scale, C(76, 147, 86), C(49, 102, 70));
        Pixel(dc, x + 9 * scale, ground - 77 * scale, 8 * scale, C(155, 184, 95));
        Pixel(dc, x + 34 * scale, ground - 63 * scale, 7 * scale, C(129, 174, 94));
    }

    void DrawHouse(HDC dc, int x, int y)
    {
        Fill(dc, x + 9, y + 57, x + 190, y + 171, C(214, 179, 119));
        Fill(dc, x + 18, y + 66, x + 184, y + 165, C(190, 142, 91));
        for (int row = 0; row < 6; ++row)
        {
            const int yy = y + 77 + row * 14;
            Line(dc, x + 20, yy, x + 181, yy, C(226, 183, 119), 2);
            for (int plank = 0; plank < 8; ++plank)
                Pixel(dc, x + 25 + plank * 20 + (row % 2) * 7, yy + 4, 2, C(155, 110, 71));
        }
        POINT roof[] = { {x - 4,y + 68}, {x + 89,y + 3}, {x + 202,y + 67}, {x + 190,y + 79}, {x + 89,y + 22}, {x + 3,y + 80} };
        Poly(dc, roof, 6, C(75, 76, 68), C(49, 56, 53));
        Line(dc, x + 16, y + 62, x + 90, y + 14, C(166, 137, 94), 3);
        Fill(dc, x + 35, y + 89, x + 78, y + 132, C(83, 117, 122));
        Frame(dc, x + 35, y + 89, x + 78, y + 132, C(238, 211, 157), 5);
        Line(dc, x + 55, y + 91, x + 55, y + 130, C(235, 206, 153), 3);
        Line(dc, x + 37, y + 111, x + 76, y + 111, C(235, 206, 153), 3);
        Fill(dc, x + 108, y + 99, x + 153, y + 171, C(105, 66, 48));
        Frame(dc, x + 105, y + 96, x + 156, y + 174, C(225, 185, 126), 4);
        EllipseFill(dc, x + 142, y + 130, x + 148, y + 136, C(232, 201, 112), C(232, 201, 112));
        Fill(dc, x + 2, y + 168, x + 197, y + 179, C(88, 78, 62));
        Fill(dc, x + 16, y + 179, x + 184, y + 186, C(122, 90, 61));
    }

    void DrawFlower(HDC dc, int x, int y, COLORREF petal)
    {
        Pixel(dc, x + 3, y + 4, 5, petal);
        Pixel(dc, x - 2, y + 8, 5, petal);
        Pixel(dc, x + 8, y + 8, 5, petal);
        Pixel(dc, x + 3, y + 12, 5, petal);
        Pixel(dc, x + 4, y + 8, 4, C(247, 214, 116));
        Line(dc, x + 5, y + 15, x + 4, y + 25, C(64, 125, 74), 2);
    }

    void DrawCharacter(HDC dc, int x, int y, float time)
    {
        const int bob = static_cast<int>(std::sin(time * 2.1f) * 2.0f);
        Fill(dc, x - 20, y + 52, x + 21, y + 58, C(60, 74, 65));
        Fill(dc, x - 16, y + 31 + bob, x - 2, y + 52 + bob, C(50, 77, 105));
        Fill(dc, x + 2, y + 31 + bob, x + 16, y + 52 + bob, C(50, 77, 105));
        Fill(dc, x - 20, y + 50 + bob, x - 1, y + 57 + bob, C(43, 39, 39));
        Fill(dc, x + 1, y + 50 + bob, x + 20, y + 57 + bob, C(43, 39, 39));
        Fill(dc, x - 20, y + 7 + bob, x + 20, y + 38 + bob, C(206, 119, 77));
        Fill(dc, x - 8, y + 10 + bob, x + 9, y + 35 + bob, C(224, 211, 164));
        Fill(dc, x - 28, y + 11 + bob, x - 20, y + 31 + bob, C(212, 174, 123));
        Fill(dc, x + 20, y + 11 + bob, x + 28, y + 31 + bob, C(212, 174, 123));
        Fill(dc, x - 13, y - 18 + bob, x + 14, y + 9 + bob, C(229, 176, 126));
        Fill(dc, x - 15, y - 23 + bob, x + 15, y - 12 + bob, C(82, 57, 47));
        Pixel(dc, x - 8, y - 7 + bob, 3, C(43, 41, 42));
        Pixel(dc, x + 6, y - 7 + bob, 3, C(43, 41, 42));
        Fill(dc, x - 17, y - 19 + bob, x + 17, y - 15 + bob, C(208, 156, 104));
        Line(dc, x + 24, y + 15 + bob, x + 55, y - 51, C(107, 73, 48), 3);
        Line(dc, x + 55, y - 51, x + 116, y - 67, C(219, 220, 195), 1);
        Pixel(dc, x + 112, y - 69, 5, C(252, 236, 191));
    }

    void DrawDock(HDC dc, int x, int y, float time)
    {
        const int bob = static_cast<int>(std::sin(time * 1.5f) * 2.0f);
        Fill(dc, x + 30, y + 75 + bob, x + 366, y + 143 + bob, C(83, 53, 43));
        Fill(dc, x + 40, y + 69 + bob, x + 376, y + 133 + bob, C(137, 91, 60));
        for (int i = 0; i < 8; ++i)
        {
            const int xx = x + 43 + i * 42;
            Fill(dc, xx, y + 70 + bob, xx + 34, y + 131 + bob, (i % 2) ? C(170, 121, 76) : C(157, 106, 67));
            Line(dc, xx + 4, y + 75 + bob, xx + 4, y + 127 + bob, C(206, 155, 99), 2);
            Line(dc, xx + 32, y + 74 + bob, xx + 32, y + 129 + bob, C(91, 60, 45), 2);
        }
        Fill(dc, x + 28, y + 63 + bob, x + 382, y + 76 + bob, C(92, 60, 45));
        Fill(dc, x + 35, y + 57 + bob, x + 388, y + 69 + bob, C(193, 145, 92));
        for (int post = 0; post < 5; ++post)
        {
            const int px = x + 55 + post * 76;
            Fill(dc, px, y + 22 + bob, px + 12, y + 73 + bob, C(105, 68, 48));
            Fill(dc, px - 5, y + 16 + bob, px + 17, y + 25 + bob, C(198, 147, 87));
        }
    }

    void DrawFishIcon(HDC dc, int x, int y, bool bright)
    {
        const COLORREF body = bright ? C(112, 205, 202) : C(159, 180, 168);
        POINT fish[] = { {x,y+11}, {x+12,y+3}, {x+28,y+5}, {x+36,y+11}, {x+28,y+17}, {x+12,y+19} };
        Poly(dc, fish, 6, body, C(51, 84, 84));
        POINT tail[] = { {x+1,y+11}, {x-8,y+4}, {x-7,y+18} };
        Poly(dc, tail, 3, C(208, 167, 105), C(87, 73, 57));
        Pixel(dc, x + 27, y + 9, 3, C(43, 51, 54));
        Line(dc, x + 13, y + 7, x + 19, y + 11, Mix(body, C(248, 231, 180), 0.45f), 2);
    }

    void DrawGearIcon(HDC dc, int cx, int cy, COLORREF color)
    {
        for (int i = 0; i < 8; ++i)
        {
            const float angle = i * 0.785398f;
            const int x1 = cx + static_cast<int>(std::cos(angle) * 14);
            const int y1 = cy + static_cast<int>(std::sin(angle) * 14);
            const int x2 = cx + static_cast<int>(std::cos(angle) * 22);
            const int y2 = cy + static_cast<int>(std::sin(angle) * 22);
            Line(dc, x1, y1, x2, y2, color, 5);
        }
        EllipseFill(dc, cx - 15, cy - 15, cx + 15, cy + 15, color, C(89, 66, 47));
        EllipseFill(dc, cx - 6, cy - 6, cx + 6, cy + 6, C(75, 73, 66), C(229, 197, 137));
    }

    void DrawExitIcon(HDC dc, int x, int y, COLORREF color)
    {
        Fill(dc, x, y - 18, x + 29, y + 20, C(109, 75, 51));
        Fill(dc, x + 5, y - 14, x + 25, y + 20, C(206, 161, 97));
        Fill(dc, x + 9, y - 10, x + 21, y + 20, C(94, 65, 49));
        EllipseFill(dc, x + 17, y + 4, x + 20, y + 7, color, color);
    }

    void DrawButton(HDC dc, RECT bounds, const wchar_t* label, int controlId, int hoverId,
        float time, int icon)
    {
        const bool hot = controlId == hoverId;
        const int lift = hot ? 3 : 0;
        const int l = bounds.left;
        const int t = bounds.top - lift;
        const int r = bounds.right;
        const int b = bounds.bottom - lift;
        Fill(dc, l + 7, b - 1, r + 4, b + 10, C(37, 45, 43));
        Fill(dc, l, t + 8, r, b - 7, hot ? C(105, 74, 49) : C(84, 61, 48));
        Fill(dc, l + 8, t + 1, r - 8, b - 2, hot ? C(173, 125, 76) : C(143, 101, 66));
        Fill(dc, l + 13, t + 7, r - 13, b - 8, hot ? C(87, 93, 74) : C(70, 80, 70));
        Frame(dc, l + 8, t + 2, r - 8, b - 2, hot ? C(248, 215, 143) : C(209, 172, 118), 2);
        Line(dc, l + 25, t + 13, r - 25, t + 13, C(118, 128, 101), 1);
        if (icon == 0)
            DrawFishIcon(dc, l + 35, t + 20, hot);
        else if (icon == 1)
            DrawGearIcon(dc, l + 48, t + 34, hot ? C(246, 210, 139) : C(221, 190, 133));
        else
            DrawExitIcon(dc, l + 34, t + 35, hot ? C(246, 210, 139) : C(221, 190, 133));
        RECT textRect{ l + 88, t + 3, r - 23, b - 4 };
        Text(dc, label, textRect, 31, FW_BOLD, hot ? C(255, 240, 198) : C(244, 224, 183), DT_SINGLELINE | DT_VCENTER | DT_LEFT);
        if (hot)
        {
            const int shimmer = static_cast<int>((std::sin(time * 4.0f) + 1.0f) * 4.0f);
            Pixel(dc, r - 28 - shimmer, t + 19, 4, C(255, 235, 174));
            Pixel(dc, r - 25 - shimmer, t + 22, 3, C(255, 235, 174));
        }
    }

    void DrawToggle(HDC dc, int x, int y, const wchar_t* label, bool enabled, int hoverId, int id)
    {
        RECT labelRect{ x, y, x + 310, y + 54 };
        Text(dc, label, labelRect, 26, FW_BOLD, C(239, 221, 185), DT_SINGLELINE | DT_VCENTER | DT_LEFT);
        const int left = x + 390;
        const int right = left + 112;
        const bool hot = hoverId == id;
        Fill(dc, left, y + 3, right, y + 51, hot ? C(116, 93, 69) : C(81, 69, 60));
        Frame(dc, left, y + 3, right, y + 51, C(209, 174, 121), 2);
        Fill(dc, left + 6, y + 8, right - 6, y + 46, enabled ? C(69, 119, 89) : C(102, 72, 65));
        RECT stateRect{ left + 7, y + 7, right - 7, y + 46 };
        Text(dc, enabled ? L"켜짐" : L"꺼짐", stateRect, 20, FW_BOLD,
            enabled ? C(231, 244, 203) : C(243, 205, 184), DT_SINGLELINE | DT_VCENTER | DT_CENTER);
        EllipseFill(dc, enabled ? right - 23 : left + 9, y + 16,
            enabled ? right - 13 : left + 19, y + 26, C(255, 230, 166), C(107, 79, 51));
    }

    void DrawScene(HDC dc, float time)
    {
        // Evening sky, distant headlands and the glowing last light of day.
        const COLORREF skyTop = C(47, 112, 139);
        const COLORREF skyHorizon = C(244, 177, 127);
        for (int y = 0; y < 385; y += 8)
        {
            const float blend = std::min(1.0f, y / 395.0f);
            Fill(dc, 0, y, kCanvasWidth, y + 9, Mix(skyTop, skyHorizon, blend));
        }
        for (int i = 0; i < 23; ++i)
        {
            const int x = (i * 137 + 43) % kCanvasWidth;
            const int y = 35 + (i * 67) % 240;
            const int pulse = static_cast<int>((std::sin(time * 1.3f + i) + 1.0f) * 1.5f);
            Pixel(dc, x, y, 2 + pulse, i % 3 == 0 ? C(255, 221, 174) : C(192, 219, 202));
        }
        DrawCloud(dc, 180 + static_cast<int>(std::sin(time * 0.12f) * 11.0f), 114, 1, C(181, 144, 126), C(247, 210, 171));
        DrawCloud(dc, 752 + static_cast<int>(std::sin(time * 0.1f + 1.0f) * 9.0f), 78, 1, C(176, 143, 132), C(248, 211, 177));
        EllipseFill(dc, 953, 175, 1102, 324, C(255, 211, 143), C(255, 221, 165));
        EllipseFill(dc, 971, 193, 1084, 306, C(255, 224, 162), C(255, 224, 162));
        for (int i = 0; i < 6; ++i)
            Fill(dc, 1000 + i * 9, 224 + (i % 2) * 13, 1050 + i * 5, 229 + (i % 2) * 13, C(255, 235, 193));

        POINT farRidge[] = { {0,353}, {87,322}, {146,337}, {249,293}, {323,322}, {418,286}, {497,326},
            {612,297}, {710,329}, {824,294}, {921,326}, {1028,282}, {1122,318}, {1280,289}, {1280,411}, {0,411} };
        Poly(dc, farRidge, static_cast<int>(std::size(farRidge)), C(106, 126, 106), C(106, 126, 106));
        POINT nearRidge[] = { {0,374}, {121,352}, {224,365}, {317,339}, {412,358}, {524,331}, {631,357},
            {738,333}, {836,357}, {930,331}, {1050,359}, {1142,335}, {1280,352}, {1280,427}, {0,427} };
        Poly(dc, nearRidge, static_cast<int>(std::size(nearRidge)), C(80, 111, 91), C(80, 111, 91));

        for (int y = 355; y < kCanvasHeight; y += 14)
        {
            const float blend = std::min(1.0f, (y - 350) / 480.0f);
            Fill(dc, 0, y, kCanvasWidth, y + 15, Mix(C(64, 151, 163), C(19, 76, 101), blend));
        }
        // Layered wave ribbons and small glints move gently across the bay.
        for (int row = 0; row < 20; ++row)
        {
            const int y = 374 + row * 17;
            const int drift = static_cast<int>(time * (10.0f + row * 0.4f)) % 180;
            for (int i = 0; i < 10; ++i)
            {
                const int x = (i * 151 + drift + row * 47) % 1390 - 45;
                const int width = 20 + ((i + row) % 4) * 9;
                const COLORREF wave = (row % 3 == 0) ? C(107, 198, 190) : C(54, 137, 153);
                Fill(dc, x, y + ((i % 3) * 2), x + width, y + 3 + ((i % 3) * 2), wave);
                if ((i + row) % 3 == 0)
                    Pixel(dc, x + width - 3, y - 2, 3, C(197, 224, 192));
            }
        }
        // The island shelf and pale, winding shore.
        POINT sand[] = { {0,405}, {246,394}, {369,403}, {480,431}, {587,454}, {698,451}, {794,469},
            {846,516}, {860,590}, {846,720}, {0,720} };
        Poly(dc, sand, static_cast<int>(std::size(sand)), C(237, 202, 137), C(217, 179, 113));
        POINT grass[] = { {0,389}, {149,383}, {289,387}, {405,407}, {511,435}, {608,444}, {715,437},
            {789,453}, {829,486}, {807,524}, {714,533}, {621,514}, {506,500}, {395,487}, {287,470}, {181,464}, {0,474} };
        Poly(dc, grass, static_cast<int>(std::size(grass)), C(123, 157, 100), C(104, 136, 88));
        POINT path[] = { {110,471}, {212,442}, {343,444}, {439,465}, {520,480}, {620,480}, {688,461},
            {730,474}, {704,496}, {630,508}, {523,503}, {426,488}, {336,466}, {215,465}, {130,488} };
        Poly(dc, path, static_cast<int>(std::size(path)), C(194, 160, 111), C(178, 143, 98));
        for (int i = 0; i < 62; ++i)
        {
            const int x = (i * 89 + 31) % 790;
            const int y = 400 + (i * 53) % 124;
            if (y < 462 || x < 645)
                Pixel(dc, x, y, (i % 3) + 2, i % 2 ? C(144, 175, 106) : C(168, 184, 112));
        }
        for (int i = 0; i < 11; ++i)
            Pixel(dc, 63 + i * 72, 480 + (i % 3) * 15, 3 + i % 3, C(245, 220, 160));

        DrawHouse(dc, 94, 262);
        DrawPine(dc, 14, 427, 1, C(42, 104, 80));
        DrawPine(dc, 70, 415, 1, C(48, 117, 83));
        DrawPine(dc, 126, 412, 1, C(39, 101, 78));
        DrawPine(dc, 183, 420, 1, C(54, 122, 84));
        DrawPine(dc, 6, 498, 1, C(38, 99, 76));
        DrawRoundTree(dc, 271, 409, 1);
        DrawRoundTree(dc, 340, 414, 1);
        DrawRoundTree(dc, 392, 424, 1);
        DrawFlower(dc, 72, 441, C(237, 173, 151));
        DrawFlower(dc, 305, 454, C(239, 210, 132));
        DrawFlower(dc, 474, 467, C(207, 170, 206));
        DrawFlower(dc, 560, 474, C(241, 179, 149));

        // Shoreline foam, stones and reeds.
        for (int i = 0; i < 18; ++i)
        {
            const int x = 844 + (i * 37) % 106;
            const int y = 516 + (i * 31) % 174;
            Fill(dc, x, y, x + 10 + i % 7, y + 3, i % 2 ? C(200, 231, 204) : C(164, 220, 203));
        }
        EllipseFill(dc, 735, 635, 794, 665, C(132, 128, 105), C(89, 100, 92));
        EllipseFill(dc, 747, 625, 783, 649, C(160, 150, 119), C(160, 150, 119));
        for (int i = 0; i < 7; ++i)
        {
            const int x = 54 + i * 23;
            Line(dc, x, 440, x - 4, 406 - (i % 3) * 9, C(86, 128, 83), 3);
            Pixel(dc, x - 6, 399 - (i % 3) * 9, 7, C(141, 173, 102));
        }

        DrawDock(dc, 838, 504, time);
        DrawCharacter(dc, 738, 568, time);
        // Scattered reflected light on water in the foreground.
        for (int i = 0; i < 24; ++i)
        {
            const int x = (i * 107 + static_cast<int>(time * 21.0f)) % 1270;
            const int y = 572 + (i * 43) % 140;
            Fill(dc, x, y, x + 8 + i % 13, y + 2, C(139, 198, 183));
        }
    }

    void DrawTitleLogo(HDC dc)
    {
        Fill(dc, 46, 51, 782, 221, C(30, 52, 54));
        Fill(dc, 52, 46, 776, 213, C(103, 78, 55));
        Fill(dc, 59, 53, 769, 205, C(45, 64, 62));
        Frame(dc, 54, 48, 773, 210, C(231, 195, 130), 3);
        Frame(dc, 64, 58, 763, 200, C(136, 153, 119), 1);
        for (int i = 0; i < 10; ++i)
        {
            Pixel(dc, 76 + i * 67, 68 + (i % 2) * 117, 4, C(234, 198, 131));
            Pixel(dc, 80 + i * 67, 72 + (i % 2) * 117, 2, C(255, 231, 171));
        }
        RECT titleRect{ 87, 65, 744, 156 };
        RECT shadowRect{ 91, 71, 748, 162 };
        Text(dc, L"물비늘의 섬", shadowRect, 76, FW_HEAVY, C(31, 45, 43), DT_SINGLELINE | DT_VCENTER | DT_LEFT);
        Text(dc, L"물비늘의 섬", titleRect, 76, FW_HEAVY, C(255, 225, 160), DT_SINGLELINE | DT_VCENTER | DT_LEFT);
        Line(dc, 92, 160, 709, 160, C(184, 153, 100), 2);
        RECT subtitle{ 94, 164, 731, 198 };
        Text(dc, L"바람이 머무는 해안에서, 오늘의 물고기를 만나다", subtitle, 22, FW_NORMAL,
            C(219, 220, 184), DT_SINGLELINE | DT_VCENTER | DT_LEFT);
        DrawFishIcon(dc, 707, 78, true);
    }

    void DrawMenu(HDC dc, int hover, float time)
    {
        Fill(dc, 887, 255, 1242, 625, C(31, 48, 48));
        Fill(dc, 895, 247, 1234, 617, C(91, 72, 54));
        Fill(dc, 902, 254, 1227, 610, C(49, 67, 61));
        Frame(dc, 893, 250, 1236, 615, C(223, 183, 119), 3);
        Frame(dc, 906, 263, 1223, 602, C(130, 149, 114), 1);
        RECT heading{ 920, 270, 1210, 313 };
        Text(dc, L"여행을 시작할까요?", heading, 23, FW_BOLD, C(229, 210, 164), DT_SINGLELINE | DT_VCENTER | DT_CENTER);
        DrawButton(dc, RECT{ 922, 323, 1207, 399 }, L"게임 시작", 1, hover, time, 0);
        DrawButton(dc, RECT{ 922, 414, 1207, 490 }, L"설정", 2, hover, time, 1);
        DrawButton(dc, RECT{ 922, 505, 1207, 581 }, L"게임 종료", 3, hover, time, 2);
        RECT footer{ 918, 584, 1213, 605 };
        Text(dc, L"마우스 클릭으로 선택", footer, 15, FW_NORMAL, C(174, 191, 157), DT_SINGLELINE | DT_VCENTER | DT_CENTER);
    }

    void DrawSettings(HDC dc, int hover, bool music, bool effects)
    {
        Fill(dc, 0, 0, kCanvasWidth, kCanvasHeight, C(27, 47, 49));
        Fill(dc, 304, 137, 982, 588, C(30, 45, 45));
        Fill(dc, 312, 129, 974, 580, C(100, 76, 54));
        Fill(dc, 321, 138, 965, 571, C(55, 69, 61));
        Frame(dc, 311, 128, 975, 581, C(230, 191, 126), 3);
        Frame(dc, 326, 143, 960, 566, C(139, 155, 118), 1);
        RECT heading{ 362, 153, 923, 220 };
        Text(dc, L"환경 설정", heading, 42, FW_BOLD, C(255, 224, 164), DT_SINGLELINE | DT_VCENTER | DT_CENTER);
        Line(dc, 369, 226, 917, 226, C(174, 144, 96), 2);
        DrawToggle(dc, 365, 270, L"배경음악", music, hover, 4);
        DrawToggle(dc, 365, 351, L"효과음", effects, hover, 5);
        RECT note{ 362, 421, 925, 466 };
        Text(dc, L"사운드는 아직 연결되지 않았습니다.", note, 18, FW_NORMAL,
            C(190, 198, 162), DT_SINGLELINE | DT_VCENTER | DT_CENTER);
        RECT closeBounds{ 496, 486, 790, 548 };
        DrawButton(dc, closeBounds, L"돌아가기", 6, hover, 0.0f, 1);
        RECT xRect{ 911, 145, 946, 184 };
        Fill(dc, 904, 143, 951, 188, hover == 6 ? C(143, 98, 68) : C(85, 69, 54));
        Frame(dc, 904, 143, 951, 188, C(222, 184, 127), 2);
        Text(dc, L"×", xRect, 33, FW_BOLD, C(255, 224, 176), DT_SINGLELINE | DT_VCENTER | DT_CENTER);
    }

    void DrawNotice(HDC dc, float seconds)
    {
        const int rise = seconds > 2.6f ? static_cast<int>((seconds - 2.6f) * 20.0f) : 0;
        const int top = 633 + rise;
        Fill(dc, 292, top, 989, top + 51, C(36, 54, 50));
        Frame(dc, 292, top, 989, top + 51, C(217, 179, 119), 2);
        RECT rect{ 306, top + 3, 975, top + 48 };
        Text(dc, L"여행 안내 창은 다음 단계에서 추가됩니다.", rect, 21, FW_BOLD,
            C(249, 226, 179), DT_SINGLELINE | DT_VCENTER | DT_CENTER);
    }
}

void TitleMode::Update(float deltaSeconds)
{
    elapsedSeconds_ += deltaSeconds;
    if (noticeSeconds_ > 0.0f)
        noticeSeconds_ = std::max(0.0f, noticeSeconds_ - deltaSeconds);
}

bool TitleMode::ToCanvas(int clientX, int clientY, int clientWidth, int clientHeight, int& canvasX, int& canvasY) const
{
    if (clientWidth <= 0 || clientHeight <= 0)
        return false;
    const float scale = std::min(clientWidth / static_cast<float>(kCanvasWidth), clientHeight / static_cast<float>(kCanvasHeight));
    const int viewWidth = static_cast<int>(kCanvasWidth * scale);
    const int viewHeight = static_cast<int>(kCanvasHeight * scale);
    const int offsetX = (clientWidth - viewWidth) / 2;
    const int offsetY = (clientHeight - viewHeight) / 2;
    if (clientX < offsetX || clientY < offsetY || clientX >= offsetX + viewWidth || clientY >= offsetY + viewHeight)
        return false;
    canvasX = static_cast<int>((clientX - offsetX) / scale);
    canvasY = static_cast<int>((clientY - offsetY) / scale);
    return true;
}

int TitleMode::ControlAt(int x, int y) const
{
    const auto in = [x, y](int l, int t, int r, int b)
    {
        return x >= l && x <= r && y >= t && y <= b;
    };
    if (settingsOpen_)
    {
        if (in(904, 143, 951, 188) || in(496, 486, 790, 548)) return 6;
        if (in(755, 273, 872, 321)) return 4;
        if (in(755, 354, 872, 402)) return 5;
        return 0;
    }
    if (in(922, 323, 1207, 399)) return 1;
    if (in(922, 414, 1207, 490)) return 2;
    if (in(922, 505, 1207, 581)) return 3;
    return 0;
}

void TitleMode::HandleMouseMove(int clientX, int clientY, int clientWidth, int clientHeight)
{
    int x = 0;
    int y = 0;
    if (!ToCanvas(clientX, clientY, clientWidth, clientHeight, x, y))
    {
        hoverControl_ = 0;
        pointerOnControl_ = false;
        return;
    }
    hoverControl_ = ControlAt(x, y);
    pointerOnControl_ = hoverControl_ != 0;
}

TitleAction TitleMode::HandleMouseClick(int clientX, int clientY, int clientWidth, int clientHeight)
{
    int x = 0;
    int y = 0;
    if (!ToCanvas(clientX, clientY, clientWidth, clientHeight, x, y))
        return TitleAction::None;
    const int control = ControlAt(x, y);
    if (settingsOpen_)
    {
        if (control == 4) musicEnabled_ = !musicEnabled_;
        else if (control == 5) effectsEnabled_ = !effectsEnabled_;
        else if (control == 6) settingsOpen_ = false;
    }
    else if (control == 1)
    {
        // The title-to-introduction transition is intentionally reserved for a later step.
        noticeSeconds_ = 3.2f;
    }
    else if (control == 2)
    {
        settingsOpen_ = true;
    }
    else if (control == 3)
    {
        return TitleAction::Quit;
    }
    return TitleAction::None;
}

void TitleMode::Draw(HDC target, int clientWidth, int clientHeight) const
{
    if (clientWidth <= 0 || clientHeight <= 0)
        return;
    HDC buffer = CreateCompatibleDC(target);
    HBITMAP bitmap = CreateCompatibleBitmap(target, clientWidth, clientHeight);
    HGDIOBJ oldBitmap = SelectObject(buffer, bitmap);
    Fill(buffer, 0, 0, clientWidth, clientHeight, C(13, 29, 36));

    const float scale = std::min(clientWidth / static_cast<float>(kCanvasWidth), clientHeight / static_cast<float>(kCanvasHeight));
    const int viewWidth = static_cast<int>(kCanvasWidth * scale);
    const int viewHeight = static_cast<int>(kCanvasHeight * scale);
    const int offsetX = (clientWidth - viewWidth) / 2;
    const int offsetY = (clientHeight - viewHeight) / 2;
    SetMapMode(buffer, MM_ANISOTROPIC);
    SetWindowExtEx(buffer, kCanvasWidth, kCanvasHeight, nullptr);
    SetViewportExtEx(buffer, viewWidth, viewHeight, nullptr);
    SetViewportOrgEx(buffer, offsetX, offsetY, nullptr);

    DrawScene(buffer, elapsedSeconds_);
    DrawTitleLogo(buffer);
    DrawMenu(buffer, hoverControl_, elapsedSeconds_);
    if (settingsOpen_)
        DrawSettings(buffer, hoverControl_, musicEnabled_, effectsEnabled_);
    else if (noticeSeconds_ > 0.0f)
        DrawNotice(buffer, noticeSeconds_);

    SetMapMode(buffer, MM_TEXT);
    SetViewportOrgEx(buffer, 0, 0, nullptr);
    BitBlt(target, 0, 0, clientWidth, clientHeight, buffer, 0, 0, SRCCOPY);
    SelectObject(buffer, oldBitmap);
    DeleteObject(bitmap);
    DeleteDC(buffer);
}
