#include "WorldMode.h"

#include <algorithm>
#include <cmath>
#include <iterator>

namespace
{
    constexpr int kCanvasWidth = 1280;
    constexpr int kCanvasHeight = 720;
    constexpr int kWorldWidth = 3600;
    constexpr int kWorldHeight = 2400;
    constexpr int kPlayerStartX = 760;
    constexpr int kPlayerStartY = 860;
    constexpr int kHomeX = 650;
    constexpr int kHomeY = 755;
    constexpr int kNaruX = 1720;
    constexpr int kNaruY = 1040;
    constexpr int kNaruHutX = 1570;
    constexpr int kNaruHutY = 900;
    constexpr int kHaeonX = 2460;
    constexpr int kHaeonY = 1450;
    constexpr int kMarketX = 2460;
    constexpr int kMarketY = 1300;
    constexpr int kDalsuX = 3070;
    constexpr int kDalsuY = 900;
    constexpr int kLighthouseX = 3100;
    constexpr int kLighthouseY = 470;
    constexpr int kDalsuHouseX = 3070;
    constexpr int kDalsuHouseY = 780;

    int RiverCenterAt(int y)
    {
        if (y < 0) return 2040;
        if (y < 400) return 2040 + y / 6;
        if (y < 800) return 2106 - (y - 400) / 4;
        if (y < 1200) return 2006 - (y - 800) / 3;
        if (y < 1600) return 1873 + (y - 1200) / 4;
        if (y < 1950) return 1973 + (y - 1600) / 3;
        return 2089 + (y - 1950) / 2;
    }

    COLORREF C(BYTE r, BYTE g, BYTE b) { return RGB(r, g, b); }

    struct WorldPalette
    {
        COLORREF grass;
        COLORREF grassLight;
        COLORREF sand;
        COLORREF water;
        COLORREF wave;
        COLORREF path;
        COLORREF tree;
        COLORREF treeLight;
        COLORREF flower;
        COLORREF snow;
    };

    WorldPalette PaletteFor(GameSeason season)
    {
        switch (season)
        {
        case GameSeason::Spring:
            return { C(128, 164, 104), C(166, 190, 120), C(236, 207, 151), C(31, 113, 143),
                C(117, 203, 201), C(191, 157, 111), C(67, 131, 84), C(131, 175, 101), C(239, 159, 184), C(239, 241, 220) };
        case GameSeason::Summer:
            return { C(112, 157, 92), C(157, 185, 102), C(242, 207, 143), C(22, 103, 133),
                C(114, 199, 194), C(197, 158, 104), C(47, 119, 75), C(118, 170, 88), C(246, 208, 116), C(239, 241, 220) };
        case GameSeason::Autumn:
            return { C(158, 143, 82), C(190, 164, 87), C(220, 181, 125), C(31, 89, 118),
                C(132, 185, 182), C(171, 126, 78), C(150, 85, 52), C(213, 139, 58), C(234, 139, 73), C(239, 241, 220) };
        case GameSeason::Winter:
        default:
            return { C(201, 218, 211), C(226, 236, 226), C(207, 222, 219), C(24, 80, 119),
                C(151, 208, 222), C(168, 190, 192), C(47, 97, 96), C(122, 163, 149), C(226, 241, 242), C(239, 247, 245) };
        }
    }

    const wchar_t* SeasonName(GameSeason season)
    {
        switch (season)
        {
        case GameSeason::Spring: return L"봄";
        case GameSeason::Summer: return L"여름";
        case GameSeason::Autumn: return L"가을";
        case GameSeason::Winter: return L"겨울";
        }
        return L"봄";
    }

    const wchar_t* StarterFish(GameSeason season)
    {
        switch (season)
        {
        case GameSeason::Spring: return L"봄도다리";
        case GameSeason::Summer: return L"파도전갱이";
        case GameSeason::Autumn: return L"단풍볼락";
        case GameSeason::Winter: return L"유빙망둑";
        }
        return L"봄도다리";
    }

    const wchar_t* FishForZone(GameSeason season, WorldMode::WaterZone zone)
    {
        if (zone == WorldMode::WaterZone::River)
        {
            switch (season)
            {
            case GameSeason::Spring: return L"벚꽃송어";
            case GameSeason::Summer: return L"은빛 피라미";
            case GameSeason::Autumn: return L"단풍잉어";
            case GameSeason::Winter: return L"얼음송어";
            }
        }
        switch (season)
        {
        case GameSeason::Spring: return L"조개돔";
        case GameSeason::Summer: return L"푸른 참치";
        case GameSeason::Autumn: return L"황금 농어";
        case GameSeason::Winter: return L"설원 대구";
        }
        return L"은빛 피라미";
    }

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

    void Line(HDC dc, int x1, int y1, int x2, int y2, COLORREF color, int width = 1)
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
        MoveToEx(dc, x1, y1, nullptr);
        LineTo(dc, x2, y2);
        SelectObject(dc, oldPen);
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

    HFONT MakeFont(int height, int weight)
    {
        return CreateFontW(height, 0, 0, 0, weight, FALSE, FALSE, FALSE,
            HANGUL_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
            CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Malgun Gothic");
    }

    void Text(HDC dc, const wchar_t* value, RECT rect, int height, int weight, COLORREF color, UINT format)
    {
        HFONT font = MakeFont(height, weight);
        HGDIOBJ old = SelectObject(dc, font);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, color);
        DrawTextW(dc, value, -1, &rect, format | DT_NOPREFIX);
        SelectObject(dc, old);
        DeleteObject(font);
    }

    void Pixel(HDC dc, int x, int y, int size, COLORREF color)
    {
        Fill(dc, x, y, x + size, y + size, color);
    }

    void DrawTree(HDC dc, int x, int y, const WorldPalette& palette, GameSeason season, int scale = 1)
    {
        Fill(dc, x - 4 * scale, y + 20 * scale, x + 7 * scale, y + 47 * scale, C(101, 70, 48));
        EllipseFill(dc, x - 29 * scale, y - 12 * scale, x + 28 * scale, y + 35 * scale, palette.tree, C(58, 94, 66));
        EllipseFill(dc, x - 13 * scale, y - 29 * scale, x + 39 * scale, y + 20 * scale, palette.treeLight, C(58, 94, 66));
        EllipseFill(dc, x - 42 * scale, y + 1 * scale, x + 8 * scale, y + 43 * scale, palette.tree, C(58, 94, 66));
        Pixel(dc, x - 9 * scale, y - 11 * scale, 7 * scale, palette.grassLight);
        Pixel(dc, x + 18 * scale, y + 2 * scale, 6 * scale, palette.treeLight);
        if (season == GameSeason::Spring)
        {
            Pixel(dc, x + 2 * scale, y - 17 * scale, 7 * scale, palette.flower);
            Pixel(dc, x - 27 * scale, y + 8 * scale, 6 * scale, palette.flower);
        }
        else if (season == GameSeason::Autumn)
        {
            Pixel(dc, x + 2 * scale, y - 17 * scale, 7 * scale, C(242, 176, 68));
            Pixel(dc, x - 27 * scale, y + 8 * scale, 6 * scale, C(198, 89, 49));
        }
        else if (season == GameSeason::Winter)
        {
            Pixel(dc, x + 2 * scale, y - 17 * scale, 7 * scale, palette.snow);
            Pixel(dc, x - 27 * scale, y + 8 * scale, 6 * scale, palette.snow);
        }
    }

    void DrawHouse(HDC dc, bool pot, const WorldPalette& palette)
    {
        Fill(dc, 188, 182, 427, 344, C(74, 57, 45));
        Fill(dc, 199, 187, 414, 332, C(197, 151, 99));
        Fill(dc, 209, 207, 404, 333, C(222, 185, 131));
        for (int row = 0; row < 5; ++row)
        {
            const int y = 220 + row * 21;
            Line(dc, 211, y, 402, y, C(185, 142, 99), 2);
        }
        POINT roof[] = { {177,210}, {300,137}, {438,210}, {420,223}, {300,163}, {195,224} };
        Poly(dc, roof, static_cast<int>(std::size(roof)), C(76, 74, 66), C(48, 53, 49));
        Line(dc, 194, 208, 300, 148, C(174, 143, 102), 3);
        if (palette.grass == C(201, 218, 211))
        {
            POINT snow[] = { {187,207}, {300,143}, {428,207}, {412,211}, {300,162}, {199,213} };
            Poly(dc, snow, static_cast<int>(std::size(snow)), palette.snow, palette.snow);
        }
        Fill(dc, 230, 225, 272, 267, C(69, 123, 140));
        Frame(dc, 229, 224, 274, 269, C(246, 215, 156), 4);
        Line(dc, 251, 227, 251, 266, C(236, 211, 162), 2);
        Fill(dc, 311, 250, 355, 332, C(104, 68, 49));
        Frame(dc, 307, 246, 359, 336, C(232, 197, 138), 4);
        EllipseFill(dc, 344, 287, 350, 293, C(247, 214, 126), C(247, 214, 126));
        Fill(dc, 183, 332, 430, 344, C(99, 75, 54));
        RECT label{ 225, 351, 390, 382 };
        Text(dc, L"내 집", label, 17, FW_BOLD, C(250, 235, 198), DT_SINGLELINE | DT_VCENTER | DT_CENTER);
        if (pot)
        {
            Fill(dc, 368, 319, 393, 338, C(132, 83, 61));
            Pixel(dc, 367, 312, 8, C(82, 143, 78));
            Pixel(dc, 381, 306, 9, palette.flower);
            Pixel(dc, 390, 315, 7, C(88, 150, 84));
        }
    }

    void DrawMarket(HDC dc)
    {
        Fill(dc, 730, 241, 928, 359, C(78, 58, 43));
        Fill(dc, 742, 263, 916, 353, C(175, 128, 76));
        Fill(dc, 725, 230, 934, 263, C(62, 75, 65));
        for (int i = 0; i < 6; ++i)
            Fill(dc, 728 + i * 34, 230, 747 + i * 34, 260, i % 2 ? C(189, 108, 72) : C(222, 190, 129));
        Fill(dc, 742, 325, 916, 339, C(99, 67, 47));
        Fill(dc, 752, 307, 798, 326, C(105, 136, 124));
        Fill(dc, 805, 304, 850, 326, C(205, 153, 87));
        Fill(dc, 857, 308, 903, 326, C(118, 151, 144));
        Frame(dc, 741, 262, 918, 354, C(227, 188, 124), 2);
        RECT sign{ 758, 271, 902, 300 };
        Text(dc, L"해온의 어물전", sign, 17, FW_BOLD, C(255, 231, 183), DT_SINGLELINE | DT_VCENTER | DT_CENTER);
    }

    void DrawLighthouse(HDC dc, const WorldPalette& palette)
    {
        Fill(dc, 1046, 152, 1168, 279, C(87, 73, 58));
        POINT tower[] = { {1061,260}, {1071,141}, {1087,105}, {1123,105}, {1140,141}, {1150,260} };
        Poly(dc, tower, 6, C(220, 204, 164), C(103, 86, 67));
        Fill(dc, 1071, 158, 1136, 177, C(163, 92, 69));
        Fill(dc, 1079, 193, 1128, 260, C(202, 181, 140));
        Fill(dc, 1080, 111, 1130, 145, C(74, 83, 78));
        Fill(dc, 1087, 116, 1123, 139, C(234, 208, 141));
        Fill(dc, 1100, 220, 1120, 260, C(82, 63, 48));
        Line(dc, 1087, 113, 1097, 88, C(67, 70, 63), 3);
        Line(dc, 1123, 113, 1113, 88, C(67, 70, 63), 3);
        if (palette.grass == C(201, 218, 211))
            Fill(dc, 1067, 139, 1144, 146, palette.snow);
    }

    void DrawDock(HDC dc)
    {
        Fill(dc, 635, 525, 795, 715, C(84, 55, 42));
        for (int row = 0; row < 10; ++row)
        {
            const int y = 529 + row * 18;
            Fill(dc, 640, y, 790, y + 14, row % 2 ? C(160, 111, 70) : C(176, 127, 81));
            Line(dc, 644, y + 2, 787, y + 2, C(206, 159, 103), 1);
            for (int post = 0; post < 3; ++post)
                Pixel(dc, 650 + post * 66, y + 7, 3, C(87, 58, 44));
        }
        for (int x : { 647, 780 })
        {
            Fill(dc, x, 510, x + 10, 551, C(94, 62, 45));
            EllipseFill(dc, x - 3, 503, x + 13, 517, C(190, 145, 91), C(93, 66, 48));
        }
    }

    void DrawHouseAt(HDC dc, int x, int y, bool pot, const WorldPalette& palette)
    {
        const int saved = SaveDC(dc);
        SetWindowOrgEx(dc, 300 - x, 344 - y, nullptr);
        DrawHouse(dc, pot, palette);
        RestoreDC(dc, saved);
    }

    void DrawMarketAt(HDC dc, int x, int y)
    {
        const int saved = SaveDC(dc);
        SetWindowOrgEx(dc, 830 - x, 359 - y, nullptr);
        DrawMarket(dc);
        RestoreDC(dc, saved);
    }

    void DrawLighthouseAt(HDC dc, int x, int y, const WorldPalette& palette)
    {
        const int saved = SaveDC(dc);
        SetWindowOrgEx(dc, 1100 - x, 260 - y, nullptr);
        DrawLighthouse(dc, palette);
        RestoreDC(dc, saved);
    }

    void DrawDockAt(HDC dc, int x, int y)
    {
        const int saved = SaveDC(dc);
        SetWindowOrgEx(dc, 715 - x, 715 - y, nullptr);
        DrawDock(dc);
        RestoreDC(dc, saved);
    }

    void DrawNaruHut(HDC dc, int x, int y, const WorldPalette& palette)
    {
        Fill(dc, x - 92, y - 73, x + 92, y + 10, C(88, 67, 49));
        Fill(dc, x - 83, y - 66, x + 83, y + 4, C(177, 135, 87));
        POINT roof[] = { {x - 108,y - 55}, {x - 3,y - 119}, {x + 108,y - 55}, {x + 92,y - 45}, {x - 2,y - 101}, {x - 94,y - 44} };
        Poly(dc, roof, static_cast<int>(std::size(roof)), C(74, 94, 83), C(48, 65, 57));
        Fill(dc, x - 58, y - 37, x - 17, y - 4, C(91, 142, 151));
        Frame(dc, x - 61, y - 40, x - 14, y - 1, C(232, 205, 153), 3);
        Fill(dc, x + 18, y - 45, x + 60, y + 3, C(102, 69, 49));
        Frame(dc, x + 14, y - 49, x + 64, y + 7, C(221, 185, 130), 3);
        Fill(dc, x - 96, y + 6, x + 96, y + 15, C(98, 74, 53));
        RECT sign{ x - 60, y - 94, x + 55, y - 69 };
        Text(dc, L"강가 낚시 오두막", sign, 14, FW_BOLD, C(255, 230, 182), DT_SINGLELINE | DT_VCENTER | DT_CENTER);
        if (palette.grass == C(201, 218, 211))
            Fill(dc, x - 104, y - 57, x + 104, y - 48, palette.snow);
    }

    void DrawDalsuHouse(HDC dc, int x, int y, const WorldPalette& palette)
    {
        Fill(dc, x - 111, y - 132, x + 112, y + 4, C(73, 59, 50));
        Fill(dc, x - 99, y - 119, x + 100, y - 3, C(190, 151, 105));
        POINT roof[] = { {x - 125,y - 111}, {x,y - 184}, {x + 125,y - 111}, {x + 107,y - 98}, {x,y - 166}, {x - 108,y - 98} };
        Poly(dc, roof, static_cast<int>(std::size(roof)), C(66, 78, 78), C(44, 54, 53));
        Fill(dc, x - 65, y - 96, x - 22, y - 52, C(92, 143, 153));
        Frame(dc, x - 69, y - 100, x - 18, y - 48, C(239, 211, 162), 4);
        Line(dc, x - 43, y - 98, x - 43, y - 51, C(226, 201, 157), 2);
        Fill(dc, x + 15, y - 63, x + 61, y + 2, C(101, 68, 49));
        Frame(dc, x + 11, y - 68, x + 65, y + 5, C(232, 194, 133), 4);
        RECT sign{ x - 62, y - 146, x + 65, y - 122 };
        Text(dc, L"달수의 등대지기 집", sign, 13, FW_BOLD, C(255, 230, 184), DT_SINGLELINE | DT_VCENTER | DT_CENTER);
        if (palette.grass == C(201, 218, 211))
            Fill(dc, x - 118, y - 113, x + 118, y - 106, palette.snow);
    }

    void DrawRoad(HDC dc, const POINT* points, int count, COLORREF color, int width)
    {
        HPEN pen = CreatePen(PS_SOLID, width, color);
        HGDIOBJ oldPen = SelectObject(dc, pen);
        HGDIOBJ oldBrush = SelectObject(dc, GetStockObject(NULL_BRUSH));
        Polyline(dc, points, count);
        SelectObject(dc, oldBrush);
        SelectObject(dc, oldPen);
        DeleteObject(pen);
    }

    void DrawRiver(HDC dc, const WorldPalette& palette, float time)
    {
        const int ys[] = { -50, 260, 560, 850, 1160, 1480, 1770, 2020, 2110 };
        POINT banks[18]{};
        POINT water[18]{};
        for (int i = 0; i < 9; ++i)
        {
            const int center = RiverCenterAt(ys[i]);
            banks[i] = { center - 135, ys[i] };
            water[i] = { center - 103, ys[i] };
            banks[17 - i] = { center + 135, ys[i] };
            water[17 - i] = { center + 103, ys[i] };
        }
        Poly(dc, banks, 18, palette.sand, palette.sand);
        Poly(dc, water, 18, palette.water, palette.water);
        for (int i = 0; i < 34; ++i)
        {
            const int y = (i * 71 + 75) % 2020;
            const int center = RiverCenterAt(y);
            const int x = center + ((i * 53) % 145) - 72;
            const int drift = static_cast<int>(time * (i % 2 ? 15.0f : -11.0f));
            const int waveX = center + ((x - center + drift + 160) % 160) - 80;
            Fill(dc, waveX, y, waveX + 18 + i % 20, y + 3, i % 3 ? palette.wave : C(196, 226, 213));
        }

        for (int bridgeY : { 1160, 1630 })
        {
            const int center = RiverCenterAt(bridgeY);
            Fill(dc, center - 150, bridgeY - 29, center + 150, bridgeY + 29, C(81, 56, 42));
            Fill(dc, center - 145, bridgeY - 23, center + 145, bridgeY + 22, C(166, 119, 77));
            for (int plank = 0; plank < 13; ++plank)
                Line(dc, center - 137 + plank * 22, bridgeY - 20, center - 137 + plank * 22, bridgeY + 19, C(110, 77, 52), 2);
            Line(dc, center - 150, bridgeY - 26, center + 150, bridgeY - 26, C(216, 176, 117), 4);
            Line(dc, center - 150, bridgeY + 25, center + 150, bridgeY + 25, C(216, 176, 117), 4);
        }
    }

    bool OnBridge(int x, int y)
    {
        for (int bridgeY : { 1160, 1630 })
        {
            const int center = RiverCenterAt(bridgeY);
            if (std::abs(y - bridgeY) < 34 && std::abs(x - center) < 155)
                return true;
        }
        return false;
    }

    void DrawPlayer(HDC dc, int x, int y, float time)
    {
        const int bob = static_cast<int>(std::sin(time * 2.8f) * 1.5f);
        EllipseFill(dc, x - 25, y - 1, x + 24, y + 8, C(68, 83, 70), C(68, 83, 70));
        Fill(dc, x - 15, y - 25 + bob, x - 3, y - 2 + bob, C(57, 60, 73));
        Fill(dc, x + 3, y - 25 + bob, x + 15, y - 2 + bob, C(57, 60, 73));
        Fill(dc, x - 19, y - 5 + bob, x - 1, y + 1 + bob, C(61, 46, 42));
        Fill(dc, x + 1, y - 5 + bob, x + 20, y + 1 + bob, C(61, 46, 42));
        Fill(dc, x - 20, y - 56 + bob, x + 20, y - 24 + bob, C(74, 126, 157));
        Fill(dc, x - 7, y - 54 + bob, x + 8, y - 27 + bob, C(231, 218, 179));
        Fill(dc, x - 26, y - 51 + bob, x - 19, y - 30 + bob, C(224, 176, 127));
        Fill(dc, x + 19, y - 51 + bob, x + 26, y - 30 + bob, C(224, 176, 127));
        Fill(dc, x - 14, y - 79 + bob, x + 14, y - 55 + bob, C(234, 183, 133));
        Fill(dc, x - 16, y - 84 + bob, x + 15, y - 75 + bob, C(77, 56, 47));
        Pixel(dc, x - 8, y - 68 + bob, 3, C(40, 42, 45));
        Pixel(dc, x + 5, y - 68 + bob, 3, C(40, 42, 45));
    }

    void DrawNaru(HDC dc, float time)
    {
        const int x = kNaruX;
        const int y = kNaruY;
        const int bob = static_cast<int>(std::sin(time * 2.2f) * 1.0f);
        EllipseFill(dc, x - 24, y - 1, x + 25, y + 8, C(65, 80, 69), C(65, 80, 69));
        Fill(dc, x - 14, y - 20, x - 4, y + 1, C(61, 68, 69));
        Fill(dc, x + 4, y - 20, x + 14, y + 1, C(61, 68, 69));
        Fill(dc, x - 20, y - 3, x - 2, y + 3, C(60, 45, 39));
        Fill(dc, x + 2, y - 3, x + 20, y + 3, C(60, 45, 39));
        Fill(dc, x - 21, y - 51 + bob, x + 21, y - 19 + bob, C(43, 135, 139));
        Fill(dc, x - 23, y - 47 + bob, x - 17, y - 28 + bob, C(240, 170, 111));
        Fill(dc, x + 17, y - 47 + bob, x + 24, y - 28 + bob, C(240, 170, 111));
        Fill(dc, x - 11, y - 49 + bob, x + 11, y - 24 + bob, C(228, 210, 167));
        Fill(dc, x - 13, y - 75 + bob, x + 13, y - 50 + bob, C(235, 177, 128));
        Fill(dc, x - 21, y - 79 + bob, x + 20, y - 72 + bob, C(91, 58, 45));
        Fill(dc, x - 15, y - 86 + bob, x + 16, y - 77 + bob, C(239, 196, 102));
        Fill(dc, x - 25, y - 79 + bob, x + 25, y - 75 + bob, C(221, 179, 89));
        Pixel(dc, x - 7, y - 63 + bob, 3, C(43, 45, 47));
        Pixel(dc, x + 5, y - 63 + bob, 3, C(43, 45, 47));
        Fill(dc, x + 16, y - 35, x + 28, y - 13, C(160, 103, 64));
        Fill(dc, x + 19, y - 32, x + 31, y - 25, C(215, 157, 90));
        Line(dc, x + 26, y - 11, x + 38, y - 58, C(114, 82, 56), 2);
        EllipseFill(dc, x + 32, y - 66, x + 46, y - 52, C(110, 163, 149), C(231, 221, 180));
    }

    void DrawHaeon(HDC dc, float time)
    {
        const int x = kHaeonX;
        const int y = kHaeonY;
        const int bob = static_cast<int>(std::sin(time * 1.7f + 1.0f) * 1.0f);
        EllipseFill(dc, x - 32, y - 1, x + 34, y + 10, C(64, 74, 62), C(64, 74, 62));
        Fill(dc, x - 21, y - 24, x - 7, y + 2, C(71, 77, 78));
        Fill(dc, x + 7, y - 24, x + 21, y + 2, C(71, 77, 78));
        Fill(dc, x - 24, y - 3, x - 5, y + 4, C(60, 43, 37));
        Fill(dc, x + 4, y - 3, x + 25, y + 4, C(60, 43, 37));
        Fill(dc, x - 29, y - 59 + bob, x + 29, y - 23 + bob, C(68, 107, 88));
        Fill(dc, x - 23, y - 59 + bob, x + 23, y - 20 + bob, C(151, 97, 64));
        Fill(dc, x - 11, y - 56 + bob, x + 13, y - 23 + bob, C(183, 131, 83));
        Fill(dc, x - 17, y - 83 + bob, x + 17, y - 55 + bob, C(221, 174, 130));
        Fill(dc, x - 21, y - 91 + bob, x + 20, y - 80 + bob, C(81, 58, 45));
        Fill(dc, x - 15, y - 97 + bob, x + 14, y - 89 + bob, C(135, 88, 58));
        Pixel(dc, x - 8, y - 72 + bob, 3, C(41, 40, 39));
        Pixel(dc, x + 7, y - 72 + bob, 3, C(41, 40, 39));
        Fill(dc, x - 10, y - 65 + bob, x + 11, y - 59 + bob, C(239, 229, 210));
        Fill(dc, x - 18, y - 37 + bob, x + 19, y - 30 + bob, C(65, 102, 83));
        Line(dc, x - 4, y - 35, x - 4, y - 22, C(226, 211, 169), 2);
    }

    void DrawDalsu(HDC dc, float time)
    {
        const int x = kDalsuX;
        const int y = kDalsuY;
        const int sway = static_cast<int>(std::sin(time * 1.2f) * 1.0f);
        EllipseFill(dc, x - 27, y - 2, x + 27, y + 8, C(62, 77, 76), C(62, 77, 76));
        Fill(dc, x - 14, y - 22, x - 4, y + 1, C(57, 64, 72));
        Fill(dc, x + 5, y - 22, x + 16, y + 1, C(57, 64, 72));
        Fill(dc, x - 24 + sway, y - 67, x + 24 + sway, y - 18, C(47, 64, 88));
        Fill(dc, x - 31 + sway, y - 62, x - 22 + sway, y - 24, C(38, 57, 81));
        Fill(dc, x + 22 + sway, y - 62, x + 31 + sway, y - 24, C(38, 57, 81));
        Fill(dc, x - 13, y - 91, x + 13, y - 65, C(195, 185, 166));
        Fill(dc, x - 18, y - 99, x + 18, y - 89, C(45, 56, 72));
        Pixel(dc, x - 6, y - 79, 3, C(44, 48, 52));
        Pixel(dc, x + 6, y - 79, 3, C(44, 48, 52));
        Fill(dc, x - 13, y - 72, x + 13, y - 66, C(176, 183, 172));
        Fill(dc, x - 5, y - 65, x + 7, y - 23, C(61, 128, 129));
        Line(dc, x + 29, y - 4, x + 36, y - 74, C(113, 79, 54), 3);
        Fill(dc, x + 29, y - 86, x + 43, y - 72, C(88, 108, 91));
        EllipseFill(dc, x + 31, y - 84, x + 41, y - 74, C(247, 212, 133), C(247, 212, 133));
    }

    void DrawNameTag(HDC dc, int x, int y, const wchar_t* name, COLORREF accent)
    {
        Fill(dc, x - 49, y - 18, x + 50, y + 8, C(44, 58, 53));
        Frame(dc, x - 49, y - 18, x + 50, y + 8, accent, 1);
        RECT rect{ x - 45, y - 17, x + 46, y + 7 };
        Text(dc, name, rect, 14, FW_BOLD, C(245, 231, 193), DT_SINGLELINE | DT_VCENTER | DT_CENTER);
    }

    void DrawFishIcon(HDC dc, int x, int y, COLORREF body)
    {
        POINT fish[] = { {x,y+10}, {x+12,y+2}, {x+30,y+4}, {x+39,y+10}, {x+30,y+17}, {x+12,y+19} };
        Poly(dc, fish, 6, body, C(51, 78, 79));
        POINT tail[] = { {x+1,y+10}, {x-8,y+3}, {x-7,y+18} };
        Poly(dc, tail, 3, C(219, 164, 104), C(82, 69, 55));
        Pixel(dc, x + 29, y + 8, 3, C(40, 46, 48));
    }

    void DrawHud(HDC dc, GameSeason season, int shells, int objectiveStep, int fishCount)
    {
        Fill(dc, 17, 16, 358, 101, C(31, 48, 47));
        Fill(dc, 23, 11, 352, 94, C(82, 66, 48));
        Fill(dc, 29, 17, 346, 88, C(48, 66, 59));
        Frame(dc, 25, 13, 350, 92, C(223, 184, 123), 2);
        RECT title{ 44, 22, 320, 57 };
        Text(dc, L"물비늘섬", title, 24, FW_BOLD, C(255, 226, 172), DT_SINGLELINE | DT_VCENTER | DT_LEFT);
        RECT date{ 45, 57, 215, 81 };
        Text(dc, SeasonName(season), date, 15, FW_BOLD, C(202, 220, 177), DT_SINGLELINE | DT_VCENTER | DT_LEFT);
        RECT count{ 217, 56, 327, 81 };
        Text(dc, fishCount ? L"물고기 있음" : L"첫째 날", count, 14, FW_NORMAL, C(215, 216, 185), DT_SINGLELINE | DT_VCENTER | DT_RIGHT);

        RECT money{ 1060, 20, 1245, 62 };
        Fill(dc, 1054, 16, 1250, 69, C(43, 57, 52));
        Frame(dc, 1054, 16, 1250, 69, C(196, 163, 109), 1);
        EllipseFill(dc, 1070, 30, 1093, 53, C(242, 196, 95), C(118, 91, 55));
        RECT shellRect{ 1100, 20, 1239, 63 };
        wchar_t amount[32]{};
        wsprintfW(amount, L"%d 조개", shells);
        Text(dc, amount, shellRect, 18, FW_BOLD, C(255, 229, 168), DT_SINGLELINE | DT_VCENTER | DT_LEFT);

        Fill(dc, 20, 117, 374, 259, C(36, 52, 48));
        Frame(dc, 20, 117, 374, 259, C(172, 150, 103), 2);
        RECT goalTitle{ 38, 126, 356, 160 };
        Text(dc, L"오늘의 첫걸음", goalTitle, 19, FW_BOLD, C(246, 221, 165), DT_SINGLELINE | DT_VCENTER | DT_LEFT);
        const wchar_t* goals[] = {
            L"나루에게 낚시를 배워보세요.",
            L"바다를 클릭해 첫 물고기를 잡으세요.",
            L"해온에게 물고기를 팔아보세요.",
            L"화분을 사거나 섬을 둘러보세요.",
            L"섬을 자유롭게 탐험해보세요."
        };
        RECT goal{ 38, 168, 353, 237 };
        Text(dc, goals[std::clamp(objectiveStep, 0, 4)], goal, 17, FW_NORMAL, C(223, 224, 193), DT_WORDBREAK | DT_LEFT | DT_VCENTER);
    }

    void DrawWorld(HDC dc, GameSeason season, float time, int playerX, int playerY,
        int bobberX, int bobberY, int fishCount, int shells, int objectiveStep,
        bool decorBought, WorldMode::FishingState fishingState)
    {
        const WorldPalette palette = PaletteFor(season);
        const bool winter = season == GameSeason::Winter;
        Fill(dc, 0, 0, kCanvasWidth, kCanvasHeight, palette.grass);

        // Seasonal grass texture and a winding path through the village.
        for (int i = 0; i < 96; ++i)
        {
            const int x = (i * 137 + 17) % kCanvasWidth;
            const int y = 31 + (i * 73 + 29) % 480;
            Pixel(dc, x, y, 3 + i % 3, i % 2 ? palette.grassLight : palette.grass);
        }
        POINT path[] = { {286,302}, {411,300}, {466,337}, {621,349}, {754,326}, {853,367},
            {846,399}, {741,367}, {627,389}, {462,371}, {391,344}, {282,342} };
        Poly(dc, path, static_cast<int>(std::size(path)), palette.path, palette.grass);
        POINT branchPath[] = { {461,349}, {498,390}, {540,430}, {565,466}, {535,481}, {516,447}, {480,409}, {443,375} };
        Poly(dc, branchPath, static_cast<int>(std::size(branchPath)), palette.path, palette.grass);

        POINT beach[] = { {0,535}, {174,532}, {357,549}, {536,536}, {711,548}, {914,531}, {1080,541}, {1280,531}, {1280,720}, {0,720} };
        Poly(dc, beach, static_cast<int>(std::size(beach)), palette.sand, palette.sand);
        POINT sea[] = { {0,588}, {171,581}, {352,598}, {536,583}, {715,599}, {906,581}, {1082,591}, {1280,580}, {1280,720}, {0,720} };
        Poly(dc, sea, static_cast<int>(std::size(sea)), palette.water, palette.water);
        for (int i = 0; i < 38; ++i)
        {
            const int x = (i * 89 + static_cast<int>(time * 17.0f)) % 1300 - 15;
            const int y = 596 + (i * 23) % 115;
            Fill(dc, x, y, x + 18 + i % 19, y + 3, i % 3 ? palette.wave : C(205, 226, 203));
        }
        for (int i = 0; i < 30; ++i)
        {
            const int x = (i * 119 + static_cast<int>(time * 10.0f)) % 1290;
            const int y = 572 + (i * 11) % 22;
            Fill(dc, x, y, x + 13 + i % 12, y + 3, i % 2 ? C(196, 226, 208) : palette.wave);
        }

        // The fishing pier and landmarks frame the first playable area.
        DrawDock(dc);
        DrawHouse(dc, decorBought, palette);
        DrawMarket(dc);
        DrawLighthouse(dc, palette);
        DrawTree(dc, 81, 277, palette, season, 1);
        DrawTree(dc, 146, 367, palette, season, 1);
        DrawTree(dc, 478, 290, palette, season, 1);
        DrawTree(dc, 990, 384, palette, season, 1);
        DrawTree(dc, 1203, 318, palette, season, 1);
        for (int i = 0; i < 15; ++i)
        {
            const int x = 36 + i * 76;
            const int y = 466 + (i % 3) * 18;
            Pixel(dc, x, y, 5, palette.flower);
            Pixel(dc, x + 7, y + 8, 4, palette.grassLight);
        }
        if (season == GameSeason::Spring || season == GameSeason::Autumn || winter)
        {
            for (int i = 0; i < 24; ++i)
            {
                const int drift = static_cast<int>(time * (winter ? 22.0f : 14.0f));
                const int x = (i * 83 + drift) % kCanvasWidth;
                const int y = winter ? (i * 51 + drift) % 565 : 185 + (i * 37 + drift) % 345;
                Pixel(dc, x, y, winter ? 3 : 4, season == GameSeason::Spring ? palette.flower
                    : (season == GameSeason::Autumn ? C(218, 136, 60) : palette.snow));
            }
        }

        DrawNaru(dc, time);
        DrawHaeon(dc, time);
        DrawDalsu(dc, time);
        DrawNameTag(dc, kNaruX, kNaruY - 103, L"나루", C(112,188,174));
        DrawNameTag(dc, kHaeonX, kHaeonY - 111, L"해온", C(223,176,107));
        DrawNameTag(dc, kDalsuX, kDalsuY - 116, L"달수", C(158,186,208));
        if (objectiveStep == 0)
        {
            EllipseFill(dc, kNaruX - 9, kNaruY - 131, kNaruX + 9, kNaruY - 113, C(247, 201, 91), C(112, 77, 46));
            RECT mark{ kNaruX - 8, kNaruY - 132, kNaruX + 8, kNaruY - 113 };
            Text(dc, L"!", mark, 16, FW_BOLD, C(73, 53, 37), DT_SINGLELINE | DT_VCENTER | DT_CENTER);
        }
        if (fishCount > 0 && objectiveStep == 2)
        {
            EllipseFill(dc, kHaeonX - 9, kHaeonY - 139, kHaeonX + 9, kHaeonY - 121, C(247, 201, 91), C(112, 77, 46));
            RECT mark{ kHaeonX - 8, kHaeonY - 140, kHaeonX + 8, kHaeonY - 121 };
            Text(dc, L"!", mark, 16, FW_BOLD, C(73, 53, 37), DT_SINGLELINE | DT_VCENTER | DT_CENTER);
        }
        DrawPlayer(dc, playerX, playerY, time);
        DrawHud(dc, season, shells, objectiveStep, fishCount);

        RECT controls{ 365, 674, 925, 708 };
        Fill(dc, 359, 671, 931, 711, C(34, 52, 51));
        Frame(dc, 359, 671, 931, 711, C(142, 156, 126), 1);
        Text(dc, L"WASD 이동   ·   클릭 낚시/대화   ·   TAB 가방   ·   E 일시정지", controls,
            14, FW_NORMAL, C(232, 225, 193), DT_SINGLELINE | DT_VCENTER | DT_CENTER);

        if (fishingState != WorldMode::FishingState::Idle)
        {
            Line(dc, playerX + 21, playerY - 38, bobberX, bobberY, C(222, 218, 184), 1);
            EllipseFill(dc, bobberX - 8, bobberY - 6, bobberX + 9, bobberY + 7,
                fishingState == WorldMode::FishingState::Bite ? C(250, 194, 102) : C(244, 231, 186), C(61, 95, 105));
            if (fishingState == WorldMode::FishingState::Bite)
            {
                RECT bite{ bobberX - 90, bobberY - 51, bobberX + 94, bobberY - 20 };
                Fill(dc, bite.left, bite.top, bite.right, bite.bottom, C(42, 60, 55));
                Text(dc, L"입질! 물가를 클릭하세요", bite, 15, FW_BOLD, C(255, 226, 159), DT_SINGLELINE | DT_VCENTER | DT_CENTER);
            }
        }
    }

    bool Inside(int x, int y, int left, int top, int right, int bottom)
    {
        return x >= left && x <= right && y >= top && y <= bottom;
    }

    void DrawDialogue(HDC dc, WorldMode::Npc npc, bool guideTalked, int fishCount,
        bool firstFishSold, bool decorBought, int shells)
    {
        Fill(dc, 27, 494, 1254, 696, C(28, 42, 43));
        Fill(dc, 34, 487, 1247, 687, C(91, 69, 49));
        Fill(dc, 41, 494, 1240, 680, C(47, 64, 58));
        Frame(dc, 33, 486, 1248, 688, C(226, 185, 124), 3);

        const wchar_t* name = L"섬 사람";
        const wchar_t* message = L"";
        if (npc == WorldMode::Npc::Naru)
        {
            name = L"나루 · 강가 안내인";
            message = guideTalked
                ? L"물가를 클릭해 찌를 던져보세요. 찌가 흔들리면 물가를 다시 클릭하면 돼요."
                : L"어서 와요! 이 섬의 물고기는 계절마다 달라요. 강이나 바닷가를 클릭해 첫 낚시를 해볼까요?";
        }
        else if (npc == WorldMode::Npc::Haeon)
        {
            name = L"해온 · 시장 상인";
            if (fishCount > 0)
                message = L"잡은 물고기를 팔면 조개를 드릴게요. 모은 조개로 집을 꾸밀 물건도 살 수 있어요.";
            else if (firstFishSold && !decorBought && shells >= 20)
                message = L"첫 물고기 판매를 축하해요! 바다유리 화분을 하나 놓아드릴까요?";
            else if (decorBought)
                message = L"화분이 집과 잘 어울리네요. 계절 어종을 잡아 일지를 채워보세요.";
            else
                message = L"물고기를 잡아오면 제가 사드릴게요. 집을 꾸밀 가구도 조금씩 들여놓고 있답니다.";
        }
        else if (npc == WorldMode::Npc::Dalsu)
        {
            name = L"달수 · 전 등대지기";
            message = L"등대 불은 꺼져 있는데, 가끔 바다 위로 빛이 비치더군. 물결을 잘 살펴보게.";
        }

        RECT nameRect{ 68, 508, 560, 544 };
        Text(dc, name, nameRect, 21, FW_BOLD, C(255, 224, 166), DT_SINGLELINE | DT_VCENTER | DT_LEFT);
        RECT messageRect{ 70, 551, 1176, 600 };
        Text(dc, message, messageRect, 18, FW_NORMAL, C(229, 225, 197), DT_WORDBREAK | DT_LEFT | DT_VCENTER);

        const wchar_t* action = L"알겠어요";
        if (npc == WorldMode::Npc::Naru && !guideTalked)
            action = L"낚시 안내 듣기";
        else if (npc == WorldMode::Npc::Haeon && fishCount > 0)
            action = L"물고기 모두 판매";
        else if (npc == WorldMode::Npc::Haeon && firstFishSold && !decorBought && shells >= 20)
            action = L"바다유리 화분 받기";
        else if (npc == WorldMode::Npc::Haeon && decorBought)
            action = L"닫기";

        Fill(dc, 771, 624, 1015, 672, C(111, 82, 51));
        Frame(dc, 771, 624, 1015, 672, C(225, 188, 129), 2);
        RECT actionRect{ 779, 626, 1008, 670 };
        Text(dc, action, actionRect, 16, FW_BOLD, C(255, 231, 183), DT_SINGLELINE | DT_VCENTER | DT_CENTER);
        Fill(dc, 1032, 624, 1207, 672, C(65, 75, 64));
        Frame(dc, 1032, 624, 1207, 672, C(167, 153, 115), 1);
        RECT closeRect{ 1038, 626, 1201, 670 };
        Text(dc, L"닫기", closeRect, 16, FW_BOLD, C(230, 223, 193), DT_SINGLELINE | DT_VCENTER | DT_CENTER);
    }

    void DrawInventory(HDC dc, const wchar_t* fishDisplayName, int fishCount)
    {
        Fill(dc, 327, 153, 955, 579, C(28, 42, 43));
        Fill(dc, 335, 145, 947, 571, C(92, 69, 48));
        Fill(dc, 343, 153, 939, 563, C(49, 65, 58));
        Frame(dc, 334, 144, 948, 572, C(227, 187, 125), 3);
        RECT title{ 381, 163, 889, 215 };
        Text(dc, L"낚시 가방", title, 31, FW_BOLD, C(255, 227, 171), DT_SINGLELINE | DT_VCENTER | DT_CENTER);

        Fill(dc, 381, 237, 535, 390, C(75, 76, 61));
        Frame(dc, 381, 237, 535, 390, C(172, 153, 111), 1);
        Line(dc, 448, 261, 488, 292, C(150, 105, 61), 4);
        Line(dc, 488, 292, 496, 356, C(227, 221, 187), 1);
        RECT rod{ 389, 355, 527, 384 };
        Text(dc, L"낡은 낚싯대", rod, 15, FW_NORMAL, C(232, 222, 190), DT_SINGLELINE | DT_VCENTER | DT_CENTER);

        Fill(dc, 559, 237, 713, 390, C(75, 76, 61));
        Frame(dc, 559, 237, 713, 390, C(172, 153, 111), 1);
        Fill(dc, 600, 275, 674, 331, C(121, 91, 58));
        RECT journal{ 567, 355, 705, 384 };
        Text(dc, L"낚시 일지", journal, 15, FW_NORMAL, C(232, 222, 190), DT_SINGLELINE | DT_VCENTER | DT_CENTER);

        Fill(dc, 737, 237, 891, 390, C(75, 76, 61));
        Frame(dc, 737, 237, 891, 390, C(172, 153, 111), 1);
        if (fishCount > 0)
        {
            DrawFishIcon(dc, 790, 276, C(116, 186, 187));
            RECT fishName{ 744, 333, 884, 360 };
            Text(dc, fishDisplayName, fishName, 16, FW_BOLD, C(245, 228, 187), DT_SINGLELINE | DT_VCENTER | DT_CENTER);
            RECT fishCountRect{ 744, 359, 884, 384 };
            wchar_t count[32]{};
            wsprintfW(count, L"× %d", fishCount);
            Text(dc, count, fishCountRect, 14, FW_NORMAL, C(206, 215, 186), DT_SINGLELINE | DT_VCENTER | DT_CENTER);
        }
        else
        {
            RECT empty{ 744, 284, 884, 358 };
            Text(dc, L"아직 잡은 물고기가 없어요", empty, 15, FW_NORMAL, C(197, 204, 177), DT_WORDBREAK | DT_CENTER | DT_VCENTER);
        }

        Fill(dc, 518, 477, 766, 526, C(84, 68, 49));
        Frame(dc, 518, 477, 766, 526, C(208, 177, 123), 1);
        RECT close{ 525, 480, 759, 523 };
        Text(dc, L"닫기   ·   TAB", close, 17, FW_BOLD, C(247, 225, 184), DT_SINGLELINE | DT_VCENTER | DT_CENTER);
    }

    void DrawOpenWorldMap(HDC dc, GameSeason season, float time, int playerX, int playerY,
        int bobberX, int bobberY, int fishCount, int objectiveStep, bool decorBought,
        WorldMode::FishingState fishingState, int cameraX, int cameraY)
    {
        const WorldPalette palette = PaletteFor(season);
        Fill(dc, 0, 0, kWorldWidth, kWorldHeight, palette.water);

        POINT shore[] = { {0,0},{3590,0},{3580,330},{3525,610},{3550,880},{3490,1120},
            {3540,1410},{3475,1670},{3500,1850},{3415,1935},{3360,2020},{3250,2075},
            {3070,2100},{2870,2075},{2670,2125},{2420,2085},{2200,2130},{1980,2090},
            {1750,2130},{1510,2085},{1280,2120},{1020,2075},{790,2125},{570,2080},{340,2110},{120,2070},{0,2080} };
        Poly(dc, shore, static_cast<int>(std::size(shore)), palette.sand, palette.sand);
        POINT island[] = { {35,20},{3545,20},{3535,330},{3480,610},{3505,880},{3445,1120},
            {3495,1410},{3430,1650},{3450,1820},{3350,1900},{3300,1960},{3180,2000},
            {3020,2015},{2860,1995},{2660,2040},{2430,2005},{2210,2050},{1980,2015},
            {1750,2050},{1520,2010},{1290,2045},{1035,2005},{800,2050},{580,2010},{350,2040},{130,2005},{35,2010} };
        Poly(dc, island, static_cast<int>(std::size(island)), palette.grass, palette.grass);

        for (int y = std::max(25, cameraY - 40); y < std::min(kWorldHeight, cameraY + kCanvasHeight + 40); y += 42)
        {
            for (int x = std::max(25, cameraX - 40); x < std::min(kWorldWidth, cameraX + kCanvasWidth + 40); x += 48)
            {
                const unsigned seed = static_cast<unsigned>((x / 48) * 73856093u ^ (y / 42) * 19349663u);
                const int px = x + static_cast<int>(seed % 23u);
                const int py = y + static_cast<int>((seed >> 8) % 19u);
                if (py > 1930 || std::abs(px - RiverCenterAt(py)) < 155) continue;
                Pixel(dc, px, py, 3 + static_cast<int>((seed >> 16) % 4u), (seed & 3u) ? palette.grassLight : palette.grass);
                if (season == GameSeason::Spring && seed % 17u == 0u) Pixel(dc, px + 7, py + 5, 4, palette.flower);
                if (season == GameSeason::Autumn && seed % 21u == 0u) Pixel(dc, px + 6, py + 4, 4, C(215, 137, 62));
                if (season == GameSeason::Winter && seed % 12u == 0u) Pixel(dc, px + 7, py + 3, 4, palette.snow);
            }
        }

        const POINT westPath[] = { {390,810},{720,840},{1050,855},{1330,905},{1580,1010},{1770,1160} };
        const POINT eastPath[] = { {1770,1160},{2080,1190},{2250,1270},{2460,1370},{2660,1260},{2780,1030},{2900,830},{3030,630} };
        const POINT northPath[] = { {570,790},{900,690},{1280,620},{1680,620},{2070,665},{2460,720},{2780,660},{3030,630} };
        DrawRoad(dc, westPath, static_cast<int>(std::size(westPath)), palette.path, 54);
        DrawRoad(dc, eastPath, static_cast<int>(std::size(eastPath)), palette.path, 50);
        DrawRoad(dc, northPath, static_cast<int>(std::size(northPath)), palette.path, 38);
        DrawRiver(dc, palette, time);

        for (int gy = std::max(90, ((cameraY - 190) / 155) * 155); gy < std::min(1940, cameraY + kCanvasHeight + 220); gy += 155)
        {
            for (int gx = std::max(60, ((cameraX - 190) / 175) * 175); gx < std::min(3390, cameraX + kCanvasWidth + 220); gx += 175)
            {
                const unsigned seed = static_cast<unsigned>((gx / 175) * 2654435761u ^ (gy / 155) * 2246822519u);
                if (seed % 4u == 0u || gy > 1840 || std::abs(gx - RiverCenterAt(gy)) < 215) continue;
                if (gx > 190 && gx < 470 && gy > 530 && gy < 835) continue;
                if (gx > 1430 && gx < 1700 && gy > 750 && gy < 1040) continue;
                if (gx > 2290 && gx < 2590 && gy > 1150 && gy < 1510) continue;
                if (gx > 2890 && gx < 3240 && gy > 320 && gy < 990) continue;
                DrawTree(dc, gx, gy, palette, season, ((seed >> 4) % 3u == 0u && gy < 600) ? 2 : 1);
            }
        }

        for (int i = 0; i < 30; ++i)
        {
            const int x = 90 + i * 106;
            const int y = 1990 + (i % 4) * 24;
            if (x < 3270) EllipseFill(dc, x, y, x + 38, y + 22, C(153,143,116), C(110,105,88));
        }
        for (int i = 0; i < 48; ++i)
        {
            const int x = (i * 89 + static_cast<int>(time * 16.0f)) % kWorldWidth;
            const int y = 2112 + (i * 47) % 250;
            Fill(dc, x, y, x + 22 + i % 20, y + 3, i % 3 ? palette.wave : C(199,229,216));
        }

        DrawHouseAt(dc, kHomeX, kHomeY, decorBought, palette);
        DrawNaruHut(dc, kNaruHutX, kNaruHutY, palette);
        DrawMarketAt(dc, kMarketX, kMarketY);
        DrawDalsuHouse(dc, kDalsuHouseX, kDalsuHouseY, palette);
        DrawLighthouseAt(dc, kLighthouseX, kLighthouseY, palette);
        DrawDockAt(dc, 3150, 2060);

        const int dockX = RiverCenterAt(1510) - 165;
        Fill(dc, dockX - 10, 1472, dockX + 145, 1532, C(91,60,43));
        for (int i = 0; i < 7; ++i)
            Fill(dc, dockX - 5 + i * 21, 1477, dockX + 12 + i * 21, 1526, i % 2 ? C(168,121,76) : C(186,137,87));

        DrawNaru(dc, time);
        DrawHaeon(dc, time);
        DrawDalsu(dc, time);
        DrawNameTag(dc, kNaruX, kNaruY - 103, L"나루", C(112,188,174));
        DrawNameTag(dc, kHaeonX, kHaeonY - 111, L"해온", C(223,176,107));
        DrawNameTag(dc, kDalsuX, kDalsuY - 116, L"달수", C(158,186,208));
        if (objectiveStep == 0)
        {
            EllipseFill(dc, kNaruX - 9, kNaruY - 131, kNaruX + 9, kNaruY - 113, C(247,201,91), C(112,77,46));
            RECT mark{ kNaruX - 8, kNaruY - 132, kNaruX + 8, kNaruY - 113 };
            Text(dc, L"!", mark, 16, FW_BOLD, C(73,53,37), DT_SINGLELINE | DT_VCENTER | DT_CENTER);
        }
        if (fishCount > 0 && objectiveStep == 2)
        {
            EllipseFill(dc, kHaeonX - 9, kHaeonY - 139, kHaeonX + 9, kHaeonY - 121, C(247,201,91), C(112,77,46));
            RECT mark{ kHaeonX - 8, kHaeonY - 140, kHaeonX + 8, kHaeonY - 121 };
            Text(dc, L"!", mark, 16, FW_BOLD, C(73,53,37), DT_SINGLELINE | DT_VCENTER | DT_CENTER);
        }
        DrawPlayer(dc, playerX, playerY, time);
        if (fishingState != WorldMode::FishingState::Idle)
        {
            Line(dc, playerX + 21, playerY - 38, bobberX, bobberY, C(222,218,184), 1);
            EllipseFill(dc, bobberX - 8, bobberY - 6, bobberX + 9, bobberY + 7,
                fishingState == WorldMode::FishingState::Bite ? C(250,194,102) : C(244,231,186), C(61,95,105));
        }

        if (season == GameSeason::Spring || season == GameSeason::Autumn || season == GameSeason::Winter)
        {
            for (int i = 0; i < 20; ++i)
            {
                const int drift = static_cast<int>(time * (season == GameSeason::Winter ? 22.0f : 13.0f));
                const int x = cameraX + ((i * 83 + drift) % kCanvasWidth);
                const int y = cameraY + 140 + (i * 37 + drift) % 440;
                Pixel(dc, x, y, season == GameSeason::Winter ? 3 : 4,
                    season == GameSeason::Spring ? palette.flower : (season == GameSeason::Autumn ? C(218,136,60) : palette.snow));
            }
        }
    }

    void DrawWorldControls(HDC dc)
    {
        RECT controls{ 365,674,925,708 };
        Fill(dc, 359,671,931,711,C(34,52,51));
        Frame(dc,359,671,931,711,C(142,156,126),1);
        Text(dc,L"WASD 이동  ·  마우스 클릭 낚시/대화  ·  TAB 가방  ·  E 일시정지",controls,
            14,FW_NORMAL,C(232,225,193),DT_SINGLELINE|DT_VCENTER|DT_CENTER);
    }

    const wchar_t* SeasonLabel(GameSeason season)
    {
        switch (season)
        {
        case GameSeason::Spring: return L"봄";
        case GameSeason::Summer: return L"여름";
        case GameSeason::Autumn: return L"가을";
        case GameSeason::Winter: return L"겨울";
        }
        return L"봄";
    }

    void DrawOpenWorldHud(HDC dc, GameSeason season, int shells, int objectiveStep, int fishCount, int playerX, int playerY)
    {
        Fill(dc, 18, 16, 370, 95, C(38,54,48));
        Fill(dc, 24, 10, 364, 88, C(75,61,45));
        Fill(dc, 30, 16, 358, 82, C(46,66,57));
        Frame(dc,24,10,364,88,C(224,187,126),2);
        RECT title{ 44,19,344,51 };
        Text(dc,L"물비늘 섬",title,23,FW_BOLD,C(255,228,176),DT_SINGLELINE|DT_VCENTER|DT_LEFT);
        RECT seasonLabel{ 45,52,180,77 };
        Text(dc,SeasonLabel(season),seasonLabel,15,FW_BOLD,C(202,222,181),DT_SINGLELINE|DT_VCENTER|DT_LEFT);
        RECT fishLabel{ 190,52,338,77 };
        wchar_t fishText[40]{};
        wsprintfW(fishText,L"물고기 %d마리",fishCount);
        Text(dc,fishText,fishLabel,14,FW_NORMAL,C(222,224,194),DT_SINGLELINE|DT_VCENTER|DT_RIGHT);

        Fill(dc,1052,15,1253,70,C(43,57,52));
        Frame(dc,1052,15,1253,70,C(196,163,109),1);
        EllipseFill(dc,1067,30,1090,53,C(242,196,95),C(118,91,55));
        RECT money{ 1097,20,1242,64 };
        wchar_t amount[40]{};
        wsprintfW(amount,L"%d 조개",shells);
        Text(dc,amount,money,18,FW_BOLD,C(255,229,168),DT_SINGLELINE|DT_VCENTER|DT_LEFT);

        Fill(dc,19,111,383,264,C(36,52,48));
        Frame(dc,19,111,383,264,C(172,150,103),2);
        RECT header{ 37,120,360,153 };
        Text(dc,L"오늘의 여정",header,19,FW_BOLD,C(246,221,165),DT_SINGLELINE|DT_VCENTER|DT_LEFT);
        const wchar_t* goals[] = {
            L"강가 오두막에서 나루를 찾아 낚시를 배워보세요.",
            L"강이나 바닷가로 가서 물을 클릭해 낚싯대를 던져보세요.",
            L"섬 반대편 시장에 있는 해온에게 물고기를 판매하세요.",
            L"조개를 모아 플레이어의 집을 꾸밀 장식을 구매하세요.",
            L"물길과 해안선을 따라 섬을 자유롭게 탐험해보세요."
        };
        RECT goal{ 37,158,362,226 };
        Text(dc,goals[std::clamp(objectiveStep,0,4)],goal,16,FW_NORMAL,C(223,224,193),DT_WORDBREAK|DT_LEFT|DT_VCENTER);

        if (objectiveStep < 4)
        {
            int targetX = kNaruX, targetY = kNaruY;
            if (objectiveStep == 1) { targetX = RiverCenterAt(1120); targetY = 1120; }
            else if (objectiveStep == 2 || objectiveStep == 3) { targetX = kHaeonX; targetY = kHaeonY; }
            const int dx = targetX - playerX;
            const int dy = targetY - playerY;
            const int distance = static_cast<int>(std::sqrt(static_cast<double>(dx * dx + dy * dy)));
            wchar_t distanceText[64]{};
            const wchar_t* destination = objectiveStep == 0 ? L"나루" : (objectiveStep == 1 ? L"강가" : L"해온의 시장");
            wsprintfW(distanceText,L"목표: %s · 약 %dm",destination,distance);
            RECT target{ 37,229,362,257 };
            Text(dc,distanceText,target,13,FW_BOLD,C(191,213,174),DT_SINGLELINE|DT_VCENTER|DT_LEFT);
        }
    }

    void DrawPause(HDC dc)
    {
        Fill(dc, 378, 184, 907, 537, C(27, 42, 42));
        Fill(dc, 386, 176, 899, 529, C(88, 66, 47));
        Fill(dc, 394, 184, 891, 521, C(49, 65, 58));
        Frame(dc, 385, 175, 900, 530, C(226, 185, 124), 3);
        RECT title{ 424, 205, 862, 266 };
        Text(dc, L"잠시 쉬어가기", title, 35, FW_BOLD, C(255, 226, 171), DT_SINGLELINE | DT_VCENTER | DT_CENTER);
        RECT controls{ 423, 283, 865, 359 };
        Text(dc, L"WASD  이동\n마우스  낚시와 대화\nTAB  인벤토리", controls, 18, FW_NORMAL,
            C(224, 222, 190), DT_LEFT | DT_WORDBREAK | DT_CENTER);
        Fill(dc, 492, 417, 803, 481, C(107, 83, 52));
        Frame(dc, 492, 417, 803, 481, C(229, 190, 128), 2);
        RECT resume{ 501, 420, 794, 478 };
        Text(dc, L"계속하기", resume, 22, FW_BOLD, C(255, 233, 188), DT_SINGLELINE | DT_VCENTER | DT_CENTER);
        RECT hint{ 413, 484, 873, 511 };
        Text(dc, L"E 키를 다시 누르면 돌아갑니다.", hint, 14, FW_NORMAL, C(190, 200, 171), DT_SINGLELINE | DT_VCENTER | DT_CENTER);
    }
}

void WorldMode::Begin(GameSeason season)
{
    season_ = season;
    elapsedSeconds_ = 0.0f;
    fishingTimer_ = 0.0f;
    toastSeconds_ = 5.5f;
    toastText_ = L"물비늘섬에 도착했어요. 나루에게 말을 걸어 낚시를 배워보세요.";
    toastText_ = L"물비늘 섬에 도착했어요. 강가 오두막의 나루를 찾아 낚시를 배워보세요.";
    playerX_ = kPlayerStartX;
    playerY_ = kPlayerStartY;
    cameraX_ = 0;
    cameraY_ = 0;
    bobberX_ = 0;
    bobberY_ = 0;
    fishCount_ = 0;
    lastFishName_ = L"아직 없음";
    shells_ = 0;
    objectiveStep_ = 0;
    guideTalked_ = false;
    firstFishSold_ = false;
    decorBought_ = false;
    paused_ = false;
    inventoryOpen_ = false;
    dialogueOpen_ = false;
    pointerOnControl_ = false;
    dialogueAfterSale_ = false;
    fishingState_ = FishingState::Idle;
    fishingZone_ = WaterZone::None;
    dialogueNpc_ = Npc::None;
    ClearInput();
    UpdateCamera();
}

void WorldMode::Update(float deltaSeconds)
{
    elapsedSeconds_ += deltaSeconds;
    if (toastSeconds_ > 0.0f)
        toastSeconds_ = std::max(0.0f, toastSeconds_ - deltaSeconds);

    if (fishingState_ == FishingState::Waiting)
    {
        fishingTimer_ -= deltaSeconds;
        if (fishingTimer_ <= 0.0f)
        {
            fishingState_ = FishingState::Bite;
            fishingTimer_ = 6.0f;
            Notify(L"입질이에요! 찌가 있는 물가를 클릭하세요.", 4.0f);
        }
    }
    else if (fishingState_ == FishingState::Bite)
    {
        fishingTimer_ -= deltaSeconds;
        if (fishingTimer_ <= 0.0f)
        {
            fishingState_ = FishingState::Idle;
            Notify(L"물고기가 지나갔어요. 다시 낚싯대를 던져보세요.");
        }
    }

    if (paused_ || inventoryOpen_ || dialogueOpen_)
        return;

    float dx = (keys_[3] ? 1.0f : 0.0f) - (keys_[1] ? 1.0f : 0.0f);
    float dy = (keys_[2] ? 1.0f : 0.0f) - (keys_[0] ? 1.0f : 0.0f);
    if (dx == 0.0f && dy == 0.0f)
        return;
    if (dx != 0.0f && dy != 0.0f)
    {
        dx *= 0.7071f;
        dy *= 0.7071f;
    }
    const float speed = 190.0f;
    const int nextX = playerX_ + static_cast<int>(dx * speed * deltaSeconds);
    const int nextY = playerY_ + static_cast<int>(dy * speed * deltaSeconds);

    auto blocked = [this](int x, int y)
    {
        if (x < 42 || x > kWorldWidth - 42 || y < 48 || y > kWorldHeight - 45)
            return true;
        if (WaterAt(x, y) != WaterZone::None && !OnBridge(x, y))
            return true;
        if (x > kHomeX - 130 && x < kHomeX + 145 && y > kHomeY - 220 && y < kHomeY + 65)
            return true;
        if (x > 2250 && x < 2600 && y > 1085 && y < 1335)
            return true;
        if (x > 1450 && x < 1685 && y > 780 && y < 930)
            return true;
        if (x > 2940 && x < 3200 && y > 580 && y < 790)
            return true;
        if (x > 2980 && x < 3210 && y > 250 && y < 520)
            return true;
        return false;
    };
    if (!blocked(nextX, playerY_))
        playerX_ = nextX;
    if (!blocked(playerX_, nextY))
        playerY_ = nextY;
    UpdateCamera();
}

bool WorldMode::ToCanvas(int clientX, int clientY, int clientWidth, int clientHeight, int& canvasX, int& canvasY) const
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

WorldMode::WaterZone WorldMode::WaterAt(int x, int y) const
{
    const int riverCenter = RiverCenterAt(y);
    const bool riverMouth = y >= 2090 && y < 2132 && std::abs(x - riverCenter) <= 104;
    if (y >= 2132 || x >= 3560 || riverMouth)
        return WaterZone::Sea;
    if (y < 2090 && std::abs(x - riverCenter) <= 101)
        return WaterZone::River;
    return WaterZone::None;
}

int WorldMode::NpcAt(int x, int y) const
{
    if (Inside(x, y, kNaruX - 34, kNaruY - 94, kNaruX + 48, kNaruY + 8)) return 1;
    if (Inside(x, y, kHaeonX - 38, kHaeonY - 106, kHaeonX + 42, kHaeonY + 9)) return 2;
    if (Inside(x, y, kDalsuX - 39, kDalsuY - 112, kDalsuX + 46, kDalsuY + 9)) return 3;
    return 0;
}

bool WorldMode::IsNearNpc(Npc npc) const
{
    int x = kNaruX;
    int y = kNaruY;
    if (npc == Npc::Haeon) { x = kHaeonX; y = kHaeonY; }
    else if (npc == Npc::Dalsu) { x = kDalsuX; y = kDalsuY; }
    const int dx = playerX_ - x;
    const int dy = playerY_ - y;
    return dx * dx + dy * dy <= 115 * 115;
}

void WorldMode::UpdateCamera()
{
    cameraX_ = std::clamp(playerX_ - kCanvasWidth / 2, 0, kWorldWidth - kCanvasWidth);
    cameraY_ = std::clamp(playerY_ - kCanvasHeight / 2, 0, kWorldHeight - kCanvasHeight);
}

void WorldMode::Notify(const wchar_t* message, float seconds)
{
    toastText_ = message;
    toastSeconds_ = seconds;
}

void WorldMode::OpenDialogue(Npc npc)
{
    dialogueNpc_ = npc;
    dialogueOpen_ = true;
    dialogueAfterSale_ = false;
}

void WorldMode::HandleMouseMove(int clientX, int clientY, int clientWidth, int clientHeight)
{
    int x = 0;
    int y = 0;
    if (!ToCanvas(clientX, clientY, clientWidth, clientHeight, x, y))
    {
        pointerOnControl_ = false;
        return;
    }
    if (paused_)
        pointerOnControl_ = Inside(x, y, 492, 417, 803, 481);
    else if (inventoryOpen_)
        pointerOnControl_ = Inside(x, y, 518, 477, 766, 526);
    else if (dialogueOpen_)
        pointerOnControl_ = Inside(x, y, 771, 624, 1207, 672);
    else
        pointerOnControl_ = NpcAt(x + cameraX_, y + cameraY_) != 0;
}

void WorldMode::HandleMouseClick(int clientX, int clientY, int clientWidth, int clientHeight)
{
    int x = 0;
    int y = 0;
    if (!ToCanvas(clientX, clientY, clientWidth, clientHeight, x, y))
        return;

    if (paused_)
    {
        if (Inside(x, y, 492, 417, 803, 481))
            paused_ = false;
        return;
    }
    if (inventoryOpen_)
    {
        if (Inside(x, y, 518, 477, 766, 526) || !Inside(x, y, 327, 144, 955, 579))
            inventoryOpen_ = false;
        return;
    }
    if (dialogueOpen_)
    {
        if (Inside(x, y, 1032, 624, 1207, 672))
        {
            dialogueOpen_ = false;
            dialogueNpc_ = Npc::None;
            return;
        }
        if (Inside(x, y, 771, 624, 1015, 672))
        {
            if (dialogueNpc_ == Npc::Naru)
            {
                guideTalked_ = true;
                objectiveStep_ = std::max(objectiveStep_, 1);
                dialogueOpen_ = false;
                dialogueNpc_ = Npc::None;
                Notify(L"좋아요. 이제 부두 아래 물가를 클릭해 찌를 던져보세요.");
                return;
            }
            if (dialogueNpc_ == Npc::Haeon && fishCount_ > 0)
            {
                const int sold = fishCount_;
                fishCount_ = 0;
                shells_ += sold * 25;
                firstFishSold_ = true;
                objectiveStep_ = 3;
                dialogueAfterSale_ = true;
                Notify(L"물고기를 팔아 조개를 받았어요. 해온에게서 화분도 살 수 있어요.");
                return;
            }
            if (dialogueNpc_ == Npc::Haeon && firstFishSold_ && !decorBought_ && shells_ >= 20)
            {
                shells_ -= 20;
                decorBought_ = true;
                objectiveStep_ = 4;
                dialogueAfterSale_ = true;
                Notify(L"바다유리 화분을 집 앞에 놓았어요.");
                return;
            }
            dialogueOpen_ = false;
            dialogueNpc_ = Npc::None;
            return;
        }
        return;
    }

    const int worldX = x + cameraX_;
    const int worldY = y + cameraY_;
    const int npc = NpcAt(worldX, worldY);
    if (npc != 0)
    {
        const Npc selected = static_cast<Npc>(npc);
        if (!IsNearNpc(selected))
        {
            Notify(L"가까이 다가가서 말을 걸어보세요.");
            return;
        }
        OpenDialogue(selected);
        return;
    }

    const WaterZone zone = WaterAt(worldX, worldY);
    if (zone != WaterZone::None)
    {
        const int dx = worldX - playerX_;
        const int dy = worldY - (playerY_ - 32);
        if (dx * dx + dy * dy > 420 * 420)
        {
            Notify(L"물가에 조금 더 가까이 가서 낚시해보세요.");
            return;
        }
        if (fishingState_ == FishingState::Bite)
        {
            const int bx = worldX - bobberX_;
            const int by = worldY - bobberY_;
            if (bx * bx + by * by <= 105 * 105)
            {
                fishingState_ = FishingState::Idle;
                fishingTimer_ = 0.0f;
                ++fishCount_;
                objectiveStep_ = 2;
                const wchar_t* name = FishForZone(season_, fishingZone_);
                lastFishName_ = name;
                wchar_t message[96]{};
                wsprintfW(message, L"%s을(를) 잡았어요! TAB 키로 가방을 확인하세요.", name);
                Notify(message, 4.0f);
            }
            return;
        }
        if (fishingState_ == FishingState::Idle)
        {
            bobberX_ = worldX;
            bobberY_ = worldY;
            fishingZone_ = zone;
            fishingState_ = FishingState::Waiting;
            fishingTimer_ = 2.0f + static_cast<float>((static_cast<int>(elapsedSeconds_ * 3.0f) % 5)) * 0.35f;
            Notify(L"찌를 던졌어요. 물결을 살펴보며 입질을 기다리세요.");
        }
        return;
    }
}

void WorldMode::HandleKeyDown(WPARAM key, bool isRepeat)
{
    if (key == 'W' || key == VK_UP) keys_[0] = true;
    if (key == 'A' || key == VK_LEFT) keys_[1] = true;
    if (key == 'S' || key == VK_DOWN) keys_[2] = true;
    if (key == 'D' || key == VK_RIGHT) keys_[3] = true;
    if (isRepeat)
        return;
    if (key == VK_TAB)
    {
        inventoryOpen_ = !inventoryOpen_;
        if (inventoryOpen_)
        {
            paused_ = false;
            dialogueOpen_ = false;
        }
    }
    else if (key == 'E')
    {
        paused_ = !paused_;
        if (paused_)
        {
            inventoryOpen_ = false;
            dialogueOpen_ = false;
        }
    }
}

void WorldMode::HandleKeyUp(WPARAM key)
{
    if (key == 'W' || key == VK_UP) keys_[0] = false;
    if (key == 'A' || key == VK_LEFT) keys_[1] = false;
    if (key == 'S' || key == VK_DOWN) keys_[2] = false;
    if (key == 'D' || key == VK_RIGHT) keys_[3] = false;
}

void WorldMode::ClearInput()
{
    for (bool& key : keys_)
        key = false;
}

void WorldMode::Draw(HDC target, int clientWidth, int clientHeight) const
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
    SetViewportOrgEx(buffer, offsetX - static_cast<int>(cameraX_ * scale),
        offsetY - static_cast<int>(cameraY_ * scale), nullptr);
    DrawOpenWorldMap(buffer, season_, elapsedSeconds_, playerX_, playerY_, bobberX_, bobberY_,
        fishCount_, objectiveStep_, decorBought_, fishingState_, cameraX_, cameraY_);
    SetViewportOrgEx(buffer, offsetX, offsetY, nullptr);
    DrawOpenWorldHud(buffer, season_, shells_, objectiveStep_, fishCount_, playerX_, playerY_);
    DrawWorldControls(buffer);
    if (dialogueOpen_)
        DrawDialogue(buffer, dialogueNpc_, guideTalked_, fishCount_, firstFishSold_, decorBought_, shells_);
    if (inventoryOpen_)
        DrawInventory(buffer, lastFishName_, fishCount_);
    if (paused_)
        DrawPause(buffer);
    if (toastSeconds_ > 0.0f && !dialogueOpen_ && !inventoryOpen_ && !paused_)
    {
        Fill(buffer, 380, 112, 902, 157, C(37, 55, 51));
        Frame(buffer, 380, 112, 902, 157, C(191, 164, 112), 1);
        RECT toast{ 390, 115, 892, 154 };
        Text(buffer, toastText_, toast, 16, FW_BOLD, C(248, 229, 185), DT_SINGLELINE | DT_VCENTER | DT_CENTER);
    }

    SetMapMode(buffer, MM_TEXT);
    SetViewportOrgEx(buffer, 0, 0, nullptr);
    BitBlt(target, 0, 0, clientWidth, clientHeight, buffer, 0, 0, SRCCOPY);
    SelectObject(buffer, oldBitmap);
    DeleteObject(bitmap);
    DeleteDC(buffer);
}
