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

    struct SeasonPalette
    {
        COLORREF skyTop;
        COLORREF skyHorizon;
        COLORREF sun;
        COLORREF sunLight;
        COLORREF farRidge;
        COLORREF nearRidge;
        COLORREF waterTop;
        COLORREF waterDeep;
        COLORREF wave;
        COLORREF waveLight;
        COLORREF sand;
        COLORREF grass;
        COLORREF grassEdge;
        COLORREF path;
        COLORREF pine;
        COLORREF treeDark;
        COLORREF treeMid;
        COLORREF treeLight;
        COLORREF flower;
    };

    SeasonPalette PaletteFor(GameSeason season)
    {
        switch (season)
        {
        case GameSeason::Spring:
            return { C(78, 147, 173), C(249, 191, 165), C(255, 215, 151), C(255, 234, 195),
                C(116, 136, 113), C(94, 125, 92), C(75, 167, 176), C(22, 103, 128),
                C(125, 211, 202), C(205, 239, 209), C(243, 211, 150), C(139, 176, 112),
                C(119, 157, 99), C(204, 167, 126), C(50, 115, 83), C(69, 145, 91),
                C(100, 169, 98), C(170, 204, 118), C(244, 168, 194) };
        case GameSeason::Autumn:
            return { C(72, 105, 135), C(232, 157, 107), C(255, 193, 125), C(255, 218, 155),
                C(131, 111, 82), C(111, 103, 70), C(61, 134, 151), C(26, 76, 100),
                C(115, 172, 168), C(210, 198, 150), C(224, 184, 128), C(171, 143, 80),
                C(148, 119, 68), C(181, 129, 83), C(89, 106, 69), C(161, 91, 52),
                C(193, 119, 55), C(224, 159, 70), C(242, 156, 83) };
        case GameSeason::Winter:
            return { C(75, 117, 155), C(183, 210, 226), C(215, 235, 244), C(244, 249, 251),
                C(132, 157, 174), C(103, 138, 158), C(60, 137, 174), C(26, 73, 112),
                C(126, 196, 214), C(207, 235, 241), C(199, 220, 221), C(213, 230, 220),
                C(169, 199, 204), C(171, 190, 194), C(42, 96, 97), C(48, 93, 94),
                C(71, 122, 119), C(118, 165, 151), C(242, 248, 249) };
        case GameSeason::Summer:
        default:
            return { C(47, 112, 139), C(244, 177, 127), C(255, 211, 143), C(255, 224, 162),
                C(106, 126, 106), C(80, 111, 91), C(64, 151, 163), C(19, 76, 101),
                C(54, 137, 153), C(107, 198, 190), C(237, 202, 137), C(123, 157, 100),
                C(104, 136, 88), C(194, 160, 111), C(48, 117, 83), C(63, 133, 83),
                C(76, 147, 86), C(129, 174, 94), C(239, 210, 132) };
        }
    }

    struct SeasonInfo
    {
        const wchar_t* name;
        const wchar_t* landscape;
        const wchar_t* rareFishOne;
        const wchar_t* rareFishTwo;
        COLORREF accent;
        COLORREF lightAccent;
    };

    const SeasonInfo& InfoFor(GameSeason season)
    {
        static const SeasonInfo info[] = {
            { L"봄", L"벚꽃잎이 흐르는 포구", L"벚꽃송어", L"은빛달고기", C(207, 119, 147), C(248, 194, 195) },
            { L"여름", L"햇살이 부서지는 푸른 만", L"청룡참치", L"유리돔", C(75, 155, 143), C(159, 219, 187) },
            { L"가을", L"단풍 숲길과 노을빛 물결", L"단풍쏨뱅이", L"노을메기", C(177, 102, 57), C(240, 183, 99) },
            { L"겨울", L"눈 내리는 포구와 얼음바다", L"빙하대구", L"별빛빙어", C(91, 137, 167), C(207, 232, 238) }
        };
        const int index = std::clamp(static_cast<int>(season), 0, 3);
        return info[index];
    }

    RECT SeasonCardBounds(int index)
    {
        const int top = 164 + index * 94;
        return RECT{ 43, top, 362, top + 80 };
    }

    RECT SeasonBackBounds()
    {
        return RECT{ 54, 48, 112, 106 };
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

    void DrawPine(HDC dc, int x, int ground, int scale, COLORREF foliage, bool snow)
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
        if (snow)
        {
            Fill(dc, x + 11 * scale, ground - 81 * scale, x + 25 * scale, ground - 76 * scale, C(227, 240, 238));
            Fill(dc, x + 1 * scale, ground - 51 * scale, x + 15 * scale, ground - 46 * scale, C(232, 242, 239));
            Fill(dc, x + 20 * scale, ground - 30 * scale, x + 34 * scale, ground - 25 * scale, C(223, 238, 233));
        }
    }

    void DrawRoundTree(HDC dc, int x, int ground, int scale, const SeasonPalette& palette, GameSeason season)
    {
        Fill(dc, x + 19 * scale, ground - 38 * scale, x + 31 * scale, ground + 3 * scale, C(118, 78, 50));
        EllipseFill(dc, x - 4 * scale, ground - 81 * scale, x + 51 * scale, ground - 31 * scale, palette.treeDark, palette.grassEdge);
        EllipseFill(dc, x + 12 * scale, ground - 96 * scale, x + 57 * scale, ground - 45 * scale, palette.treeMid, palette.grassEdge);
        EllipseFill(dc, x - 19 * scale, ground - 61 * scale, x + 30 * scale, ground - 19 * scale, palette.treeDark, palette.grassEdge);
        Pixel(dc, x + 9 * scale, ground - 77 * scale, 8 * scale, palette.treeLight);
        Pixel(dc, x + 34 * scale, ground - 63 * scale, 7 * scale, palette.treeLight);
        if (season == GameSeason::Spring)
        {
            Pixel(dc, x + 20 * scale, ground - 84 * scale, 8 * scale, palette.flower);
            Pixel(dc, x + 42 * scale, ground - 70 * scale, 7 * scale, palette.flower);
            Pixel(dc, x - 5 * scale, ground - 55 * scale, 7 * scale, palette.flower);
        }
        else if (season == GameSeason::Autumn)
        {
            Pixel(dc, x + 20 * scale, ground - 84 * scale, 8 * scale, palette.flower);
            Pixel(dc, x + 42 * scale, ground - 70 * scale, 7 * scale, C(225, 171, 75));
            Pixel(dc, x - 5 * scale, ground - 55 * scale, 7 * scale, C(211, 115, 55));
        }
        else if (season == GameSeason::Winter)
        {
            Pixel(dc, x + 20 * scale, ground - 84 * scale, 8 * scale, C(223, 239, 237));
            Pixel(dc, x + 42 * scale, ground - 70 * scale, 7 * scale, C(223, 239, 237));
        }
    }

    void DrawHouse(HDC dc, int x, int y, bool snow)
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
        if (snow)
        {
            POINT snowCap[] = { {x + 5,y + 65}, {x + 89,y + 8}, {x + 194,y + 66}, {x + 180,y + 68},
                {x + 89,y + 25}, {x + 15,y + 72} };
            Poly(dc, snowCap, 6, C(225, 239, 235), C(225, 239, 235));
        }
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

    void DrawScene(HDC dc, float time, GameSeason season)
    {
        const SeasonPalette palette = PaletteFor(season);
        const bool winter = season == GameSeason::Winter;
        // Evening sky, distant headlands and the glowing last light of day.
        for (int y = 0; y < 385; y += 8)
        {
            const float blend = std::min(1.0f, y / 395.0f);
            Fill(dc, 0, y, kCanvasWidth, y + 9, Mix(palette.skyTop, palette.skyHorizon, blend));
        }
        for (int i = 0; i < 23; ++i)
        {
            const int x = (i * 137 + 43) % kCanvasWidth;
            const int y = 35 + (i * 67) % 240;
            const int pulse = static_cast<int>((std::sin(time * 1.3f + i) + 1.0f) * 1.5f);
            Pixel(dc, x, y, 2 + pulse, i % 3 == 0 ? C(255, 221, 174) : C(192, 219, 202));
        }
        const COLORREF cloudLight = winter ? C(222, 235, 239) : C(248, 211, 177);
        const COLORREF cloudShadow = winter ? C(164, 190, 205) : C(181, 144, 126);
        DrawCloud(dc, 180 + static_cast<int>(std::sin(time * 0.12f) * 11.0f), 114, 1, cloudShadow, cloudLight);
        DrawCloud(dc, 752 + static_cast<int>(std::sin(time * 0.1f + 1.0f) * 9.0f), 78, 1, cloudShadow, cloudLight);
        EllipseFill(dc, 953, 175, 1102, 324, palette.sun, palette.sunLight);
        EllipseFill(dc, 971, 193, 1084, 306, palette.sunLight, palette.sunLight);
        for (int i = 0; i < 6; ++i)
            Fill(dc, 1000 + i * 9, 224 + (i % 2) * 13, 1050 + i * 5, 229 + (i % 2) * 13, palette.sunLight);

        POINT farRidge[] = { {0,353}, {87,322}, {146,337}, {249,293}, {323,322}, {418,286}, {497,326},
            {612,297}, {710,329}, {824,294}, {921,326}, {1028,282}, {1122,318}, {1280,289}, {1280,411}, {0,411} };
        Poly(dc, farRidge, static_cast<int>(std::size(farRidge)), palette.farRidge, palette.farRidge);
        POINT nearRidge[] = { {0,374}, {121,352}, {224,365}, {317,339}, {412,358}, {524,331}, {631,357},
            {738,333}, {836,357}, {930,331}, {1050,359}, {1142,335}, {1280,352}, {1280,427}, {0,427} };
        Poly(dc, nearRidge, static_cast<int>(std::size(nearRidge)), palette.nearRidge, palette.nearRidge);

        for (int y = 355; y < kCanvasHeight; y += 14)
        {
            const float blend = std::min(1.0f, (y - 350) / 480.0f);
            Fill(dc, 0, y, kCanvasWidth, y + 15, Mix(palette.waterTop, palette.waterDeep, blend));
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
                const COLORREF wave = (row % 3 == 0) ? palette.waveLight : palette.wave;
                Fill(dc, x, y + ((i % 3) * 2), x + width, y + 3 + ((i % 3) * 2), wave);
                if ((i + row) % 3 == 0)
                    Pixel(dc, x + width - 3, y - 2, 3, palette.waveLight);
            }
        }
        // The island shelf and pale, winding shore.
        POINT sand[] = { {0,405}, {246,394}, {369,403}, {480,431}, {587,454}, {698,451}, {794,469},
            {846,516}, {860,590}, {846,720}, {0,720} };
        Poly(dc, sand, static_cast<int>(std::size(sand)), palette.sand, palette.grassEdge);
        POINT grass[] = { {0,389}, {149,383}, {289,387}, {405,407}, {511,435}, {608,444}, {715,437},
            {789,453}, {829,486}, {807,524}, {714,533}, {621,514}, {506,500}, {395,487}, {287,470}, {181,464}, {0,474} };
        Poly(dc, grass, static_cast<int>(std::size(grass)), palette.grass, palette.grassEdge);
        POINT path[] = { {110,471}, {212,442}, {343,444}, {439,465}, {520,480}, {620,480}, {688,461},
            {730,474}, {704,496}, {630,508}, {523,503}, {426,488}, {336,466}, {215,465}, {130,488} };
        Poly(dc, path, static_cast<int>(std::size(path)), palette.path, palette.grassEdge);
        for (int i = 0; i < 62; ++i)
        {
            const int x = (i * 89 + 31) % 790;
            const int y = 400 + (i * 53) % 124;
            if (y < 462 || x < 645)
                Pixel(dc, x, y, (i % 3) + 2, i % 2 ? palette.grassEdge : Mix(palette.grass, C(231, 228, 190), 0.2f));
        }
        for (int i = 0; i < 11; ++i)
            Pixel(dc, 63 + i * 72, 480 + (i % 3) * 15, 3 + i % 3, palette.flower);

        DrawHouse(dc, 94, 262, winter);
        DrawPine(dc, 14, 427, 1, palette.pine, winter);
        DrawPine(dc, 70, 415, 1, Mix(palette.pine, palette.treeMid, 0.16f), winter);
        DrawPine(dc, 126, 412, 1, palette.pine, winter);
        DrawPine(dc, 183, 420, 1, Mix(palette.pine, palette.treeMid, 0.2f), winter);
        DrawPine(dc, 6, 498, 1, palette.pine, winter);
        DrawRoundTree(dc, 271, 409, 1, palette, season);
        DrawRoundTree(dc, 340, 414, 1, palette, season);
        DrawRoundTree(dc, 392, 424, 1, palette, season);
        DrawFlower(dc, 72, 441, palette.flower);
        DrawFlower(dc, 305, 454, palette.flower);
        DrawFlower(dc, 474, 467, palette.flower);
        DrawFlower(dc, 560, 474, palette.flower);

        // Shoreline foam, stones and reeds.
        for (int i = 0; i < 18; ++i)
        {
            const int x = 844 + (i * 37) % 106;
            const int y = 516 + (i * 31) % 174;
            Fill(dc, x, y, x + 10 + i % 7, y + 3, i % 2 ? palette.waveLight : palette.wave);
        }
        EllipseFill(dc, 735, 635, 794, 665, winter ? C(185, 204, 206) : C(132, 128, 105), C(89, 100, 92));
        EllipseFill(dc, 747, 625, 783, 649, winter ? C(218, 232, 232) : C(160, 150, 119), winter ? C(218, 232, 232) : C(160, 150, 119));
        for (int i = 0; i < 7; ++i)
        {
            const int x = 54 + i * 23;
            Line(dc, x, 440, x - 4, 406 - (i % 3) * 9, palette.grassEdge, 3);
            Pixel(dc, x - 6, 399 - (i % 3) * 9, 7, palette.treeLight);
        }

        DrawDock(dc, 838, 504, time);
        DrawCharacter(dc, 738, 568, time);
        // Scattered reflected light on water in the foreground.
        for (int i = 0; i < 24; ++i)
        {
            const int x = (i * 107 + static_cast<int>(time * 21.0f)) % 1270;
            const int y = 572 + (i * 43) % 140;
            Fill(dc, x, y, x + 8 + i % 13, y + 2, palette.waveLight);
        }

        if (season == GameSeason::Spring || season == GameSeason::Autumn || winter)
        {
            for (int i = 0; i < 24; ++i)
            {
                const int drift = static_cast<int>(time * (winter ? 18.0f : 11.0f + (i % 4) * 2.0f));
                const int x = (i * 97 + drift) % kCanvasWidth;
                const int y = winter ? (i * 53 + drift) % 600 : 206 + (i * 41 + drift) % 360;
                const COLORREF particle = season == GameSeason::Spring ? palette.flower
                    : (season == GameSeason::Autumn ? (i % 2 ? C(226, 157, 65) : C(191, 91, 48)) : C(231, 243, 241));
                Pixel(dc, x, y, winter ? 3 : 4, particle);
            }
        }
    }

    void DrawPixelScene(HDC target, float time, GameSeason season)
    {
        constexpr int pixelWidth = kCanvasWidth / 2;
        constexpr int pixelHeight = kCanvasHeight / 2;
        HDC scene = CreateCompatibleDC(target);
        HBITMAP bitmap = CreateCompatibleBitmap(target, pixelWidth, pixelHeight);
        HGDIOBJ oldBitmap = SelectObject(scene, bitmap);
        SetMapMode(scene, MM_ANISOTROPIC);
        SetWindowExtEx(scene, kCanvasWidth, kCanvasHeight, nullptr);
        SetViewportExtEx(scene, pixelWidth, pixelHeight, nullptr);
        SetViewportOrgEx(scene, 0, 0, nullptr);
        DrawScene(scene, time, season);
        SetMapMode(scene, MM_TEXT);
        SetViewportOrgEx(scene, 0, 0, nullptr);
        SetStretchBltMode(target, COLORONCOLOR);
        StretchBlt(target, 0, 0, kCanvasWidth, kCanvasHeight, scene, 0, 0, pixelWidth, pixelHeight, SRCCOPY);
        SelectObject(scene, oldBitmap);
        DeleteObject(bitmap);
        DeleteDC(scene);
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

    void DrawSeasonSymbol(HDC dc, GameSeason season, int x, int y, COLORREF accent, COLORREF lightAccent)
    {
        if (season == GameSeason::Spring)
        {
            DrawFlower(dc, x - 5, y - 14, accent);
            Pixel(dc, x + 13, y - 10, 4, lightAccent);
            Pixel(dc, x - 15, y + 1, 4, lightAccent);
        }
        else if (season == GameSeason::Summer)
        {
            EllipseFill(dc, x - 11, y - 11, x + 12, y + 12, lightAccent, accent);
            for (int i = 0; i < 8; ++i)
            {
                const float angle = i * 0.785398f;
                Line(dc, x + static_cast<int>(std::cos(angle) * 15), y + static_cast<int>(std::sin(angle) * 15),
                    x + static_cast<int>(std::cos(angle) * 21), y + static_cast<int>(std::sin(angle) * 21), accent, 2);
            }
        }
        else if (season == GameSeason::Autumn)
        {
            POINT leaf[] = { {x - 16,y + 2}, {x - 7,y - 12}, {x + 9,y - 17}, {x + 15,y - 5},
                {x + 10,y + 10}, {x - 3,y + 16} };
            Poly(dc, leaf, static_cast<int>(std::size(leaf)), lightAccent, accent);
            Line(dc, x - 8, y + 7, x + 9, y - 7, accent, 2);
        }
        else
        {
            Line(dc, x - 17, y, x + 17, y, lightAccent, 2);
            Line(dc, x, y - 17, x, y + 17, lightAccent, 2);
            Line(dc, x - 12, y - 12, x + 12, y + 12, accent, 2);
            Line(dc, x - 12, y + 12, x + 12, y - 12, accent, 2);
            Pixel(dc, x - 3, y - 3, 6, C(243, 249, 247));
        }
    }

    void DrawSeasonCard(HDC dc, int index, GameSeason hovered, GameSeason selected)
    {
        const GameSeason season = static_cast<GameSeason>(index);
        const SeasonInfo& info = InfoFor(season);
        const RECT bounds = SeasonCardBounds(index);
        const bool hot = season == hovered;
        const bool chosen = season == selected;
        Fill(dc, bounds.left + 5, bounds.top + 6, bounds.right + 5, bounds.bottom + 8, C(28, 40, 41));
        Fill(dc, bounds.left, bounds.top, bounds.right, bounds.bottom,
            chosen ? C(66, 87, 70) : (hot ? C(64, 78, 68) : C(45, 61, 59)));
        Fill(dc, bounds.left, bounds.top + 5, bounds.left + 7, bounds.bottom - 5,
            chosen ? info.lightAccent : info.accent);
        Frame(dc, bounds.left, bounds.top, bounds.right, bounds.bottom,
            chosen ? info.lightAccent : (hot ? info.accent : C(130, 143, 119)), chosen ? 3 : (hot ? 2 : 1));
        DrawSeasonSymbol(dc, season, bounds.left + 40, bounds.top + 39, info.accent, info.lightAccent);

        RECT nameRect{ bounds.left + 76, bounds.top + 7, bounds.right - 92, bounds.top + 43 };
        Text(dc, info.name, nameRect, 29, FW_BOLD, C(249, 229, 190), DT_SINGLELINE | DT_VCENTER | DT_LEFT);
        RECT hintRect{ bounds.left + 77, bounds.top + 43, bounds.right - 9, bounds.bottom - 5 };
        Text(dc, info.landscape, hintRect, 15, FW_NORMAL, C(195, 205, 173), DT_SINGLELINE | DT_VCENTER | DT_LEFT);

        if (chosen)
        {
            Fill(dc, bounds.right - 83, bounds.top + 11, bounds.right - 12, bounds.top + 34, info.accent);
            RECT chosenRect{ bounds.right - 80, bounds.top + 12, bounds.right - 15, bounds.top + 33 };
            Text(dc, L"선택됨", chosenRect, 13, FW_BOLD, C(255, 245, 216), DT_SINGLELINE | DT_VCENTER | DT_CENTER);
        }
    }

    void DrawSeasonSelection(HDC dc, int hoveredSeason, int selectedSeason)
    {
        const GameSeason preview = static_cast<GameSeason>(std::clamp(hoveredSeason, 0, 3));
        const GameSeason selected = static_cast<GameSeason>(std::clamp(selectedSeason, 0, 3));
        const SeasonInfo& info = InfoFor(preview);
        const SeasonInfo& selectedInfo = InfoFor(selected);
        Fill(dc, 31, 28, 1246, 127, C(30, 47, 48));
        Fill(dc, 37, 23, 1240, 119, C(81, 66, 51));
        Fill(dc, 43, 29, 1234, 113, C(45, 63, 59));
        Frame(dc, 39, 25, 1238, 117, C(222, 184, 124), 3);
        const RECT back = SeasonBackBounds();
        Fill(dc, back.left, back.top, back.right, back.bottom, C(91, 72, 51));
        Frame(dc, back.left, back.top, back.right, back.bottom, C(224, 190, 132), 2);
        Line(dc, back.left + 36, back.top + 29, back.left + 18, back.top + 29, C(255, 226, 174), 3);
        Line(dc, back.left + 18, back.top + 29, back.left + 28, back.top + 19, C(255, 226, 174), 3);
        Line(dc, back.left + 18, back.top + 29, back.left + 28, back.top + 39, C(255, 226, 174), 3);

        RECT heading{ 131, 34, 720, 78 };
        Text(dc, L"계절을 선택하세요", heading, 35, FW_BOLD, C(255, 226, 173), DT_SINGLELINE | DT_VCENTER | DT_LEFT);
        RECT subheading{ 133, 75, 820, 108 };
        Text(dc, L"계절 카드에 마우스를 올려 풍경과 희귀 물고기를 미리 보세요.", subheading, 17, FW_NORMAL,
            C(201, 211, 181), DT_SINGLELINE | DT_VCENTER | DT_LEFT);

        Fill(dc, 1035, 47, 1208, 100, C(64, 80, 65));
        Frame(dc, 1035, 47, 1208, 100, selectedInfo.accent, 2);
        RECT selectedLabel{ 1045, 49, 1198, 70 };
        Text(dc, L"현재 선택", selectedLabel, 13, FW_NORMAL, C(191, 202, 171), DT_SINGLELINE | DT_VCENTER | DT_CENTER);
        RECT selectedValue{ 1045, 69, 1198, 97 };
        Text(dc, selectedInfo.name, selectedValue, 23, FW_BOLD, selectedInfo.lightAccent, DT_SINGLELINE | DT_VCENTER | DT_CENTER);

        for (int i = 0; i < 4; ++i)
            DrawSeasonCard(dc, i, preview, selected);

        Fill(dc, 782, 151, 1239, 574, C(27, 42, 43));
        Fill(dc, 790, 145, 1231, 566, C(89, 68, 49));
        Fill(dc, 798, 153, 1223, 558, C(48, 65, 59));
        Frame(dc, 789, 144, 1232, 567, C(225, 185, 123), 3);
        Frame(dc, 804, 159, 1217, 552, C(132, 151, 117), 1);

        RECT panelEyebrow{ 831, 171, 1190, 200 };
        Text(dc, L"계절 미리보기", panelEyebrow, 16, FW_BOLD, info.lightAccent, DT_SINGLELINE | DT_VCENTER | DT_LEFT);
        RECT seasonName{ 827, 198, 1200, 259 };
        Text(dc, info.name, seasonName, 45, FW_BOLD, C(255, 228, 177), DT_SINGLELINE | DT_VCENTER | DT_LEFT);
        RECT landscape{ 831, 258, 1200, 296 };
        Text(dc, info.landscape, landscape, 21, FW_NORMAL, C(216, 219, 183), DT_SINGLELINE | DT_VCENTER | DT_LEFT);
        Line(dc, 830, 306, 1195, 306, C(151, 131, 93), 2);

        RECT rareHeading{ 831, 319, 1194, 354 };
        Text(dc, L"대표 희귀 물고기", rareHeading, 20, FW_BOLD, C(239, 218, 173), DT_SINGLELINE | DT_VCENTER | DT_LEFT);
        DrawFishIcon(dc, 844, 369, true);
        RECT fishOne{ 891, 362, 1118, 401 };
        Text(dc, info.rareFishOne, fishOne, 23, FW_BOLD, C(242, 228, 192), DT_SINGLELINE | DT_VCENTER | DT_LEFT);
        Fill(dc, 1125, 368, 1190, 395, info.accent);
        RECT rareOne{ 1127, 369, 1188, 394 };
        Text(dc, L"희귀", rareOne, 15, FW_BOLD, C(255, 244, 216), DT_SINGLELINE | DT_VCENTER | DT_CENTER);

        DrawFishIcon(dc, 844, 427, true);
        RECT fishTwo{ 891, 420, 1118, 459 };
        Text(dc, info.rareFishTwo, fishTwo, 23, FW_BOLD, C(242, 228, 192), DT_SINGLELINE | DT_VCENTER | DT_LEFT);
        Fill(dc, 1125, 426, 1190, 453, info.accent);
        RECT rareTwo{ 1127, 427, 1188, 452 };
        Text(dc, L"희귀", rareTwo, 15, FW_BOLD, C(255, 244, 216), DT_SINGLELINE | DT_VCENTER | DT_CENTER);

        Line(dc, 830, 473, 1195, 473, C(151, 131, 93), 1);
        RECT chooseHelp{ 827, 481, 1200, 525 };
        Text(dc, L"카드를 클릭하면 이 계절이 선택됩니다.", chooseHelp, 17, FW_NORMAL,
            C(201, 211, 181), DT_SINGLELINE | DT_VCENTER | DT_CENTER);
        RECT startLater{ 827, 521, 1200, 546 };
        Text(dc, L"게임 시작은 다음 단계에서 연결됩니다.", startLater, 14, FW_NORMAL,
            C(164, 185, 154), DT_SINGLELINE | DT_VCENTER | DT_CENTER);
    }

    void DrawGameExplanation(HDC dc, float time, GameSeason season, int hover)
    {
        const SeasonInfo& info = InfoFor(season);
        Fill(dc, 31, 28, 1246, 127, C(30, 47, 48));
        Fill(dc, 37, 23, 1240, 119, C(81, 66, 51));
        Fill(dc, 43, 29, 1234, 113, C(45, 63, 59));
        Frame(dc, 39, 25, 1238, 117, C(222, 184, 124), 3);
        RECT heading{ 69, 38, 847, 83 };
        Text(dc, L"물비늘섬에 오신 걸 환영해요", heading, 35, FW_BOLD,
            C(255, 226, 173), DT_SINGLELINE | DT_VCENTER | DT_LEFT);

        const wchar_t* seasonLine = L"";
        switch (season)
        {
        case GameSeason::Spring:
            seasonLine = L"벚꽃잎이 물 위를 떠다니는 봄날, 섬에서의 새로운 생활이 시작됩니다.";
            break;
        case GameSeason::Summer:
            seasonLine = L"햇살이 부서지는 푸른 만에서 여름의 첫 낚시를 시작합니다.";
            break;
        case GameSeason::Autumn:
            seasonLine = L"단풍잎이 하구로 흘러드는 가을, 물고기들이 섬으로 돌아옵니다.";
            break;
        case GameSeason::Winter:
            seasonLine = L"눈 내리는 포구에서 고요한 겨울 바다의 물결을 살펴봅니다.";
            break;
        }
        RECT seasonDescription{ 72, 79, 955, 109 };
        Text(dc, seasonLine, seasonDescription, 16, FW_NORMAL,
            C(203, 214, 184), DT_SINGLELINE | DT_VCENTER | DT_LEFT);

        Fill(dc, 1035, 47, 1208, 100, C(64, 80, 65));
        Frame(dc, 1035, 47, 1208, 100, info.accent, 2);
        RECT seasonLabel{ 1045, 49, 1198, 70 };
        Text(dc, L"시작 계절", seasonLabel, 13, FW_NORMAL, C(191, 202, 171), DT_SINGLELINE | DT_VCENTER | DT_CENTER);
        RECT seasonValue{ 1045, 69, 1198, 97 };
        Text(dc, info.name, seasonValue, 23, FW_BOLD, info.lightAccent, DT_SINGLELINE | DT_VCENTER | DT_CENTER);

        // Story and goals panel.
        Fill(dc, 38, 157, 757, 590, C(27, 42, 43));
        Fill(dc, 46, 151, 749, 582, C(89, 68, 49));
        Fill(dc, 54, 159, 741, 574, C(48, 65, 59));
        Frame(dc, 45, 150, 750, 583, C(225, 185, 123), 3);
        Frame(dc, 60, 165, 735, 568, C(132, 151, 117), 1);
        RECT storyHeading{ 88, 180, 700, 227 };
        Text(dc, L"낡은 집과 오래된 낚시 일지", storyHeading, 27, FW_BOLD,
            C(248, 221, 167), DT_SINGLELINE | DT_VCENTER | DT_LEFT);
        RECT storyBody{ 91, 233, 699, 329 };
        Text(dc,
            L"오래 비어 있던 집을 돌보고, 계절마다 달라지는 섬을 자유롭게 둘러보세요. 바다와 강에서 물고기를 낚아 일지를 채우고, 항구 상인에게 팔아 집을 꾸밀 수 있습니다. 물고기와 함께 발견되는 오래된 흔적은 섬의 비밀로 이어집니다.",
            storyBody, 19, FW_NORMAL, C(224, 222, 190), DT_WORDBREAK | DT_LEFT | DT_TOP);
        Line(dc, 89, 342, 705, 342, C(151, 131, 93), 2);

        RECT goalHeading{ 89, 356, 704, 396 };
        Text(dc, L"섬에서 해볼 일", goalHeading, 22, FW_BOLD, C(239, 218, 173), DT_SINGLELINE | DT_VCENTER | DT_LEFT);
        const wchar_t* goals[] = {
            L"계절마다 다른 물고기를 찾아 도감을 채우기",
            L"물고기를 팔아 나만의 집으로 꾸미기",
            L"낚시 일지의 단서로 섬의 비밀 알아가기"
        };
        for (int i = 0; i < 3; ++i)
        {
            const int y = 405 + i * 48;
            Pixel(dc, 96, y + 13, 9, info.lightAccent);
            RECT goalRect{ 119, y, 700, y + 37 };
            Text(dc, goals[i], goalRect, 18, FW_NORMAL, C(217, 220, 187), DT_SINGLELINE | DT_VCENTER | DT_LEFT);
        }
        RECT seasonNote{ 88, 548, 705, 568 };
        Text(dc, info.landscape, seasonNote, 14, FW_NORMAL, info.lightAccent, DT_SINGLELINE | DT_VCENTER | DT_LEFT);

        // Controls panel.
        Fill(dc, 777, 157, 1240, 590, C(27, 42, 43));
        Fill(dc, 785, 151, 1232, 582, C(89, 68, 49));
        Fill(dc, 793, 159, 1224, 574, C(48, 65, 59));
        Frame(dc, 784, 150, 1233, 583, C(225, 185, 123), 3);
        Frame(dc, 799, 165, 1218, 568, C(132, 151, 117), 1);
        RECT controlsHeading{ 827, 180, 1190, 224 };
        Text(dc, L"기본 조작", controlsHeading, 27, FW_BOLD, C(248, 221, 167), DT_SINGLELINE | DT_VCENTER | DT_LEFT);
        Line(dc, 827, 231, 1194, 231, C(151, 131, 93), 2);

        const wchar_t* keys[] = { L"W  A  S  D", L"마우스", L"TAB", L"E" };
        const wchar_t* actions[] = { L"캐릭터 이동", L"낚시와 상호작용", L"인벤토리 열기", L"일시정지" };
        for (int i = 0; i < 4; ++i)
        {
            const int y = 250 + i * 62;
            Fill(dc, 829, y, 967, y + 45, C(73, 78, 63));
            Frame(dc, 829, y, 967, y + 45, C(177, 154, 111), 1);
            RECT keyRect{ 834, y + 2, 962, y + 42 };
            Text(dc, keys[i], keyRect, i == 0 ? 19 : 17, FW_BOLD, C(255, 229, 178), DT_SINGLELINE | DT_VCENTER | DT_CENTER);
            RECT actionRect{ 986, y + 2, 1195, y + 42 };
            Text(dc, actions[i], actionRect, 18, FW_NORMAL, C(225, 221, 190), DT_SINGLELINE | DT_VCENTER | DT_LEFT);
        }

        const RECT backBounds{ 54, 620, 356, 682 };
        Fill(dc, backBounds.left + 4, backBounds.top + 5, backBounds.right + 4, backBounds.bottom + 7, C(28, 40, 41));
        Fill(dc, backBounds.left, backBounds.top, backBounds.right, backBounds.bottom,
            hover == 20 ? C(112, 81, 52) : C(83, 66, 51));
        Frame(dc, backBounds.left, backBounds.top, backBounds.right, backBounds.bottom,
            hover == 20 ? C(251, 218, 151) : C(220, 183, 123), 2);
        RECT backText{ 69, 623, 343, 679 };
        Text(dc, L"계절 선택으로 돌아가기", backText, 20, FW_BOLD, C(250, 230, 191), DT_SINGLELINE | DT_VCENTER | DT_CENTER);
        RECT nextStep{ 376, 624, 866, 682 };
        Text(dc, L"안내를 확인했다면 섬으로 출발하세요.", nextStep, 16, FW_NORMAL,
            C(225, 226, 199), DT_SINGLELINE | DT_VCENTER | DT_CENTER);
        DrawButton(dc, RECT{ 890, 620, 1224, 682 }, L"섬으로 출발", 21, hover, time, 0);
    }
}

void TitleMode::Update(float deltaSeconds)
{
    elapsedSeconds_ += deltaSeconds;
    if (noticeSeconds_ > 0.0f)
        noticeSeconds_ = std::max(0.0f, noticeSeconds_ - deltaSeconds);
}

void TitleMode::ReturnToTitle()
{
    settingsOpen_=false;
    seasonSelectionOpen_=false;
    explanationOpen_=false;
    hoverControl_=0;
    pointerOnControl_=false;
    previewSeason_=selectedSeason_;
    noticeSeconds_=0.0f;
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
    if (explanationOpen_)
    {
        if (in(54, 620, 356, 682)) return 20;
        if (in(890, 620, 1224, 682)) return 21;
        return 0;
    }
    if (seasonSelectionOpen_)
    {
        const RECT back = SeasonBackBounds();
        if (in(back.left, back.top, back.right, back.bottom)) return 14;
        for (int i = 0; i < 4; ++i)
        {
            const RECT card = SeasonCardBounds(i);
            if (in(card.left, card.top, card.right, card.bottom)) return 10 + i;
        }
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
        if (seasonSelectionOpen_)
            previewSeason_ = selectedSeason_;
        return;
    }
    hoverControl_ = ControlAt(x, y);
    pointerOnControl_ = hoverControl_ != 0;
    if (seasonSelectionOpen_)
    {
        if (hoverControl_ >= 10 && hoverControl_ <= 13)
            previewSeason_ = static_cast<GameSeason>(hoverControl_ - 10);
        else
            previewSeason_ = selectedSeason_;
    }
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
    else if (explanationOpen_)
    {
        if (control == 20)
        {
            explanationOpen_ = false;
            seasonSelectionOpen_ = true;
            previewSeason_ = selectedSeason_;
            hoverControl_ = 0;
        }
        else if (control == 21)
        {
            return TitleAction::StartGame;
        }
    }
    else if (seasonSelectionOpen_)
    {
        if (control >= 10 && control <= 13)
        {
            selectedSeason_ = static_cast<GameSeason>(control - 10);
            previewSeason_ = selectedSeason_;
            seasonSelectionOpen_ = false;
            explanationOpen_ = true;
            hoverControl_ = 0;
        }
        else if (control == 14)
        {
            seasonSelectionOpen_ = false;
            hoverControl_ = 0;
        }
    }
    else if (control == 1)
    {
        seasonSelectionOpen_ = true;
        previewSeason_ = selectedSeason_;
        noticeSeconds_ = 0.0f;
        hoverControl_ = 0;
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

    if (explanationOpen_)
    {
        DrawPixelScene(buffer, elapsedSeconds_, selectedSeason_);
        DrawGameExplanation(buffer, elapsedSeconds_, selectedSeason_, hoverControl_);
    }
    else if (seasonSelectionOpen_)
    {
        const int hoveredSeason = (hoverControl_ >= 10 && hoverControl_ <= 13)
            ? hoverControl_ - 10 : static_cast<int>(selectedSeason_);
        DrawPixelScene(buffer, elapsedSeconds_, static_cast<GameSeason>(hoveredSeason));
        DrawSeasonSelection(buffer, hoveredSeason, static_cast<int>(selectedSeason_));
    }
    else
    {
        DrawPixelScene(buffer, elapsedSeconds_, GameSeason::Summer);
        DrawTitleLogo(buffer);
        DrawMenu(buffer, hoverControl_, elapsedSeconds_);
        if (settingsOpen_)
            DrawSettings(buffer, hoverControl_, musicEnabled_, effectsEnabled_);
        else if (noticeSeconds_ > 0.0f)
            DrawNotice(buffer, noticeSeconds_);
    }

    SetMapMode(buffer, MM_TEXT);
    SetViewportOrgEx(buffer, 0, 0, nullptr);
    BitBlt(target, 0, 0, clientWidth, clientHeight, buffer, 0, 0, SRCCOPY);
    SelectObject(buffer, oldBitmap);
    DeleteObject(bitmap);
    DeleteDC(buffer);
}
