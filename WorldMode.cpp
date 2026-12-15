#include "WorldMode.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iterator>
#include <string>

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

    const wchar_t* FishForRarity(GameSeason season, WorldMode::WaterZone zone, int rarity)
    {
        if(rarity<=0)
            return FishForZone(season,zone);
        if(zone==WorldMode::WaterZone::River)
        {
            if(rarity==1)
            {
                switch(season)
                {
                case GameSeason::Spring: return L"유리은어";
                case GameSeason::Summer: return L"금빛피라미";
                case GameSeason::Autumn: return L"청단풍잉어";
                case GameSeason::Winter: return L"서리산천어";
                }
            }
            switch(season)
            {
            case GameSeason::Spring: return L"달빛산천어";
            case GameSeason::Summer: return L"여울비단잉어";
            case GameSeason::Autumn: return L"황금단풍잉어";
            case GameSeason::Winter: return L"빙하룡송어";
            }
        }
        if(rarity==1)
        {
            switch(season)
            {
            case GameSeason::Spring: return L"연분홍돔";
            case GameSeason::Summer: return L"파도청새치";
            case GameSeason::Autumn: return L"호박농어";
            case GameSeason::Winter: return L"별빛대구";
            }
        }
        switch(season)
        {
        case GameSeason::Spring: return L"벚꽃진주돔";
        case GameSeason::Summer: return L"태양왕참치";
        case GameSeason::Autumn: return L"달빛홍갈치";
        case GameSeason::Winter: return L"북극별대구";
        }
        return L"벚꽃진주돔";
    }

    int FishSaleValue(int rarity)
    {
        return rarity>=2?360:(rarity==1?150:60);
    }

    const wchar_t* RarityLabel(int rarity)
    {
        return rarity>=2?L"희귀":(rarity==1?L"고급":L"일반");
    }

    COLORREF RarityColor(int rarity)
    {
        return rarity>=2?C(245,190,105):(rarity==1?C(139,205,195):C(199,207,181));
    }

    constexpr int kFruitKindCount=12;
    constexpr int kFruitPatchCount=13;

    enum class FruitRarity { Common, Uncommon, Rare };

    struct FruitInfo
    {
        const wchar_t* name;
        FruitRarity rarity;
        int rareFishBonus;
        COLORREF berryColor;
        COLORREF leafColor;
    };

    const FruitInfo kFruitCatalog[kFruitKindCount]={
        {L"산딸기",FruitRarity::Common,4,C(200,67,76),C(71,133,77)},
        {L"벚꽃앵두",FruitRarity::Uncommon,8,C(242,151,174),C(77,137,88)},
        {L"달빛딸기",FruitRarity::Rare,14,C(180,139,229),C(66,119,91)},
        {L"블루베리",FruitRarity::Common,4,C(71,103,194),C(63,125,73)},
        {L"햇살살구",FruitRarity::Uncommon,8,C(248,164,77),C(75,135,68)},
        {L"태양베리",FruitRarity::Rare,14,C(255,211,81),C(64,122,65)},
        {L"산머루",FruitRarity::Common,4,C(111,79,164),C(130,100,54)},
        {L"단풍사과",FruitRarity::Uncommon,8,C(220,94,55),C(144,104,51)},
        {L"황금석류",FruitRarity::Rare,14,C(233,162,54),C(130,87,49)},
        {L"설원베리",FruitRarity::Common,4,C(192,71,91),C(55,112,95)},
        {L"서리배",FruitRarity::Uncommon,8,C(142,203,194),C(55,108,95)},
        {L"유빙월귤",FruitRarity::Rare,14,C(130,212,226),C(48,101,94)}
    };

    struct FruitPatch
    {
        int x;
        int y;
        int fruitProfile;
        int yield;
    };

    const FruitPatch kFruitPatches[kFruitPatchCount]={
        {440,430,0,3},{1020,540,0,3},{1260,1250,0,3},{820,1620,0,2},{2750,580,0,3},{3290,1250,0,2},
        {520,1240,1,2},{1320,760,1,2},{2700,1530,1,2},{3350,1730,1,2},
        {700,980,0,3},
        {1130,1800,2,1},{2840,1030,2,1}
    };

    constexpr std::uint32_t kSeasonSaveMagic=0x4D42534Cu;
    constexpr std::uint32_t kSeasonSaveVersion=1u;

    struct SeasonSaveRecord
    {
        std::uint32_t magic=kSeasonSaveMagic;
        std::uint32_t version=kSeasonSaveVersion;
        std::uint32_t byteSize=0;
        int season=0;
        float elapsedSeconds=0.0f;
        float fishingTimer=0.0f;
        float fishProgress=0.0f;
        float lineTension=0.0f;
        float fightSurgeTimer=0.0f;
        float fightSurgeSeconds=0.0f;
        float fishingClickPulse=0.0f;
        int playerX=0;
        int playerY=0;
        int bobberX=0;
        int bobberY=0;
        int fishCount=0;
        int fishSaleValue=0;
        int lastFishRarity=0;
        int rodUpgradeLevel=0;
        int gold=0;
        int objectiveStep=0;
        int rareFishBonus=0;
        int rareBuffCatches=0;
        int fishingState=0;
        int fishingZone=0;
        int lastFishZone=0;
        int activeBuildingId=0;
        std::uint32_t fishRngState=0;
        std::uint8_t flags=0;
        int fruitCounts[12]{};
        std::uint8_t fruitHarvested[kFruitPatchCount]{};
        int decorOwned[kHomeDecorItemCount]{};
        HouseInteriorMode::Snapshot houseState{};
        NpcInteriorMode::Snapshot naruState{};
        NpcInteriorMode::Snapshot haeonState{};
        NpcInteriorMode::Snapshot dalsuState{};
    };

    std::wstring SeasonSavePath(GameSeason season)
    {
        wchar_t localData[MAX_PATH]{};
        DWORD length=GetEnvironmentVariableW(L"LOCALAPPDATA",localData,MAX_PATH);
        if(length==0 || length>=MAX_PATH)
            return {};
        std::wstring directory(localData);
        directory+=L"\\Gamesogong";
        if(!CreateDirectoryW(directory.c_str(),nullptr) && GetLastError()!=ERROR_ALREADY_EXISTS)
            return {};
        const wchar_t* seasonName=season==GameSeason::Spring?L"spring":
            (season==GameSeason::Summer?L"summer":
                (season==GameSeason::Autumn?L"autumn":L"winter"));
        return directory+L"\\season_"+seasonName+L".sav";
    }

    bool WriteSeasonSave(const SeasonSaveRecord& record,GameSeason season)
    {
        const std::wstring path=SeasonSavePath(season);
        if(path.empty()) return false;
        const std::wstring tempPath=path+L".tmp";
        HANDLE file=CreateFileW(tempPath.c_str(),GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,
            FILE_ATTRIBUTE_NORMAL,nullptr);
        if(file==INVALID_HANDLE_VALUE) return false;
        DWORD written=0;
        const bool wrote=WriteFile(file,&record,static_cast<DWORD>(sizeof(record)),&written,nullptr) &&
            written==sizeof(record) && FlushFileBuffers(file);
        CloseHandle(file);
        if(!wrote)
        {
            DeleteFileW(tempPath.c_str());
            return false;
        }
        if(!MoveFileExW(tempPath.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))
        {
            DeleteFileW(tempPath.c_str());
            return false;
        }
        return true;
    }

    bool ReadSeasonSave(SeasonSaveRecord& record,GameSeason season)
    {
        const std::wstring path=SeasonSavePath(season);
        if(path.empty()) return false;
        HANDLE file=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,
            FILE_ATTRIBUTE_NORMAL,nullptr);
        if(file==INVALID_HANDLE_VALUE) return false;
        LARGE_INTEGER fileSize{};
        if(!GetFileSizeEx(file,&fileSize) || fileSize.QuadPart!=sizeof(record))
        {
            CloseHandle(file);
            return false;
        }
        DWORD read=0;
        const bool readOk=ReadFile(file,&record,static_cast<DWORD>(sizeof(record)),&read,nullptr) &&
            read==sizeof(record);
        CloseHandle(file);
        return readOk && record.magic==kSeasonSaveMagic && record.version==kSeasonSaveVersion &&
            record.byteSize==sizeof(record) && record.season==static_cast<int>(season);
    }

    int SeasonIndex(GameSeason season)
    {
        switch(season)
        {
        case GameSeason::Spring: return 0;
        case GameSeason::Summer: return 1;
        case GameSeason::Autumn: return 2;
        case GameSeason::Winter: return 3;
        }
        return 0;
    }

    int FruitIndexForSeason(GameSeason season,int profile)
    {
        return SeasonIndex(season)*3+std::clamp(profile,0,2);
    }

    const wchar_t* FruitRarityLabel(FruitRarity rarity)
    {
        switch(rarity)
        {
        case FruitRarity::Common: return L"일반";
        case FruitRarity::Uncommon: return L"고급";
        case FruitRarity::Rare: return L"희귀";
        }
        return L"일반";
    }

    COLORREF FruitRarityColor(FruitRarity rarity)
    {
        switch(rarity)
        {
        case FruitRarity::Common: return C(197,207,178);
        case FruitRarity::Uncommon: return C(130,204,188);
        case FruitRarity::Rare: return C(246,194,102);
        }
        return C(197,207,178);
    }

    struct RodUpgradeInfo
    {
        const wchar_t* name;
        const wchar_t* description;
        int price;
        int bonusPoints;
    };

    constexpr int kRodUpgradeCount = 3;
    const RodUpgradeInfo kRodUpgrades[kRodUpgradeCount] = {
        { L"튼튼한 릴", L"부드러운 회전축과 균형추로 줄을 안정시킵니다.", 350, 3 },
        { L"유리섬유 낚싯대", L"가벼운 탄성과 정밀한 찌 감각을 더합니다.", 850, 5 },
        { L"달빛 장대", L"섬의 오래된 은빛 합금으로 마지막 손질을 합니다.", 1800, 7 }
    };

    int RodRareBonus(int level)
    {
        int bonus = 0;
        for (int i = 0; i < std::clamp(level, 0, kRodUpgradeCount); ++i)
            bonus += kRodUpgrades[i].bonusPoints;
        return bonus;
    }

    const wchar_t* RodName(int level)
    {
        switch (std::clamp(level,0,kRodUpgradeCount))
        {
        case 1: return L"튼튼한 릴 낚싯대";
        case 2: return L"유리섬유 낚싯대";
        case 3: return L"달빛 장대";
        default: return L"낡은 낚싯대";
        }
    }

    constexpr int kDecorOfferCount = kHomeDecorItemCount;
    constexpr int kOffersPerPage = 6;
    constexpr int kShopPageCount = (kDecorOfferCount + kOffersPerPage - 1) / kOffersPerPage;
    const HomeDecorItem* kDecorOffers = kHomeDecorItems;

    RECT OfferBounds(int slot)
    {
        const int column = slot % 2;
        const int row = slot / 2;
        const int left = column == 0 ? 218 : 634;
        const int top = 166 + row * 109;
        return RECT{ left, top, left + 398, top + 99 };
    }

    RECT ShopBuyBounds() { return RECT{ 884, 557, 1042, 616 }; }
    RECT ShopSellBounds() { return RECT{ 784, 102, 1002, 146 }; }
    RECT ShopCloseBounds() { return RECT{ 1030, 87, 1080, 137 }; }
    RECT ShopPreviousBounds() { return RECT{ 520, 101, 556, 141 }; }
    RECT ShopNextBounds() { return RECT{ 604, 101, 640, 141 }; }
    RECT MiniMapBounds() { return RECT{ 19, 505, 234, 664 }; }
    RECT MiniMapArea() { return RECT{ 29, 514, 224, 655 }; }
    RECT WorldMapPanel() { return RECT{ 91, 38, 1189, 682 }; }
    RECT WorldMapArea() { return RECT{ 116, 81, 1164, 640 }; }
    RECT WorldMapClose() { return RECT{ 1118, 51, 1170, 103 }; }

    int OfferAt(int x, int y, int page)
    {
        for (int slot = 0; slot < kOffersPerPage; ++slot)
        {
            const RECT bounds = OfferBounds(slot);
            if (x >= bounds.left && x <= bounds.right && y >= bounds.top && y <= bounds.bottom)
            {
                const int offerIndex = page * kOffersPerPage + slot;
                return offerIndex < kDecorOfferCount ? offerIndex : -1;
            }
        }
        return -1;
    }

    bool InsideRect(int x, int y, RECT bounds)
    {
        return x >= bounds.left && x <= bounds.right && y >= bounds.top && y <= bounds.bottom;
    }

    RECT FruitInventorySlotBounds(int slot)
    {
        const int left = 381 + slot * 178;
        return RECT{ left, 405, left + 154, 470 };
    }

    RECT RodUpgradePanelBounds() { return RECT{ 178, 54, 1102, 666 }; }
    RECT RodUpgradeCloseBounds() { return RECT{ 1025, 75, 1074, 124 }; }
    RECT RodUpgradeCardBounds(int slot)
    {
        const int top = 160 + slot * 124;
        return RECT{ 220, top, 1060, top + 110 };
    }
    RECT RodUpgradeButtonBounds(int slot)
    {
        const RECT card = RodUpgradeCardBounds(slot);
        return RECT{ card.right - 206, card.top + 31, card.right - 18, card.top + 82 };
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

    void RoundBox(HDC dc, int left, int top, int right, int bottom, COLORREF fill, COLORREF border, int radius = 14, int borderWidth = 1)
    {
        HPEN pen = CreatePen(PS_SOLID, borderWidth, border);
        HBRUSH brush = CreateSolidBrush(fill);
        HGDIOBJ oldPen = SelectObject(dc, pen);
        HGDIOBJ oldBrush = SelectObject(dc, brush);
        RoundRect(dc, left, top, right, bottom, radius, radius);
        SelectObject(dc, oldBrush);
        SelectObject(dc, oldPen);
        DeleteObject(brush);
        DeleteObject(pen);
    }

    void Line(HDC dc, int x1, int y1, int x2, int y2, COLORREF color, int width);
    void Pixel(HDC dc, int x, int y, int size, COLORREF color);

    void DrawOrnatePanel(HDC dc, RECT bounds, COLORREF face = C(43,61,55), COLORREF trim = C(225,187,126))
    {
        RoundBox(dc, bounds.left + 7, bounds.top + 8, bounds.right + 7, bounds.bottom + 8, C(25,36,36), C(25,36,36), 18, 1);
        RoundBox(dc, bounds.left, bounds.top, bounds.right, bounds.bottom, C(94,69,48), C(40,45,39), 18, 2);
        RoundBox(dc, bounds.left + 5, bounds.top + 5, bounds.right - 5, bounds.bottom - 5, C(53,68,58), trim, 15, 2);
        RoundBox(dc, bounds.left + 11, bounds.top + 11, bounds.right - 11, bounds.bottom - 11, face, C(133,146,111), 12, 1);
        Line(dc, bounds.left + 24, bounds.top + 17, bounds.right - 24, bounds.top + 17, trim, 1);
        Pixel(dc, bounds.left + 15, bounds.top + 15, 4, C(247,220,161));
        Pixel(dc, bounds.right - 19, bounds.top + 15, 4, C(247,220,161));
        Pixel(dc, bounds.left + 15, bounds.bottom - 19, 4, C(173,137,88));
        Pixel(dc, bounds.right - 19, bounds.bottom - 19, 4, C(173,137,88));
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
            ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Malgun Gothic");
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

    void DrawNpcPortrait(HDC dc, WorldMode::Npc npc, int x, int y)
    {
        const int anchorX = npc == WorldMode::Npc::Naru ? kNaruX : (npc == WorldMode::Npc::Haeon ? kHaeonX : kDalsuX);
        const int anchorY = npc == WorldMode::Npc::Naru ? kNaruY : (npc == WorldMode::Npc::Haeon ? kHaeonY : kDalsuY);
        const int saved = SaveDC(dc);
        SetWindowOrgEx(dc, anchorX - x, anchorY - y, nullptr);
        if (npc == WorldMode::Npc::Naru) DrawNaru(dc, 0.0f);
        else if (npc == WorldMode::Npc::Haeon) DrawHaeon(dc, 0.0f);
        else if (npc == WorldMode::Npc::Dalsu) DrawDalsu(dc, 0.0f);
        RestoreDC(dc, saved);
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

    void DrawBerryIcon(HDC dc, int x, int y, COLORREF berry, COLORREF leaf, int scale)
    {
        const int s = std::max(1, scale);
        EllipseFill(dc, x - 12*s, y - 8*s, x + 12*s, y + 10*s, C(41,54,43), C(41,54,43));
        Fill(dc, x - 2*s, y - 11*s, x + 2*s, y - 5*s, C(112,83,49));
        EllipseFill(dc, x - 10*s, y - 13*s, x, y - 7*s, leaf, C(47,83,52));
        EllipseFill(dc, x - 2*s, y - 15*s, x + 8*s, y - 8*s, leaf, C(47,83,52));
        EllipseFill(dc, x - 8*s, y - 5*s, x - 1*s, y + 2*s, berry, C(82,56,49));
        EllipseFill(dc, x + 1*s, y - 5*s, x + 8*s, y + 2*s, berry, C(82,56,49));
        EllipseFill(dc, x - 4*s, y + 1*s, x + 4*s, y + 8*s, berry, C(82,56,49));
        Pixel(dc, x - 5*s, y - 3*s, std::max(1, s*2), C(255,222,177));
        Pixel(dc, x + 3*s, y - 3*s, std::max(1, s*2), C(255,222,177));
    }

    void DrawFruitPatch(HDC dc, int x, int y, const FruitInfo& fruit, bool picked, unsigned variation)
    {
        Fill(dc, x - 39, y + 8, x + 40, y + 17, C(69,83,55));
        EllipseFill(dc, x - 35, y - 24, x + 4, y + 15, fruit.leafColor, C(48,82,51));
        const COLORREF brightLeaf = RGB(
            std::min(255, GetRValue(fruit.leafColor) + 12),
            std::min(255, GetGValue(fruit.leafColor) + 14),
            std::min(255, GetBValue(fruit.leafColor) + 8));
        EllipseFill(dc, x - 8, y - 34, x + 31, y + 14, brightLeaf, C(48,82,51));
        EllipseFill(dc, x + 7, y - 19, x + 39, y + 14, fruit.leafColor, C(48,82,51));
        Fill(dc, x - 9, y - 4, x + 14, y + 13, C(105,74,47));
        Fill(dc, x - 5, y - 4, x + 10, y + 10, C(133,91,54));
        for (int i = 0; i < 5; ++i)
        {
            const int leafX = x - 25 + static_cast<int>((variation >> (i * 3)) % 47u);
            const int leafY = y - 25 + (i % 3) * 8;
            Pixel(dc, leafX, leafY, 4, (i % 2) ? fruit.leafColor : C(168,190,111));
        }
        if (!picked)
        {
            const int berryCount = fruit.rarity == FruitRarity::Rare ? 9 : (fruit.rarity == FruitRarity::Uncommon ? 7 : 6);
            for (int i = 0; i < berryCount; ++i)
            {
                const int bx = x - 23 + (i * 19 + static_cast<int>(variation % 13u)) % 48;
                const int by = y - 15 + (i * 11 + static_cast<int>((variation >> 5) % 9u)) % 27;
                EllipseFill(dc, bx - 4, by - 4, bx + 4, by + 4, fruit.berryColor, C(86,54,45));
                Pixel(dc, bx - 2, by - 2, 2, C(255,232,183));
            }
            if (fruit.rarity == FruitRarity::Rare)
            {
                Pixel(dc, x + 27, y - 28, 3, C(255,232,160));
                Pixel(dc, x - 31, y - 15, 2, C(255,232,160));
            }
        }
    }

    void DrawHud(HDC dc, GameSeason season, int gold, int objectiveStep, int fishCount)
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
        wsprintfW(amount, L"%d G", gold);
        Text(dc, amount, shellRect, 18, FW_BOLD, C(255, 229, 168), DT_SINGLELINE | DT_VCENTER | DT_LEFT);

        Fill(dc, 20, 117, 374, 259, C(36, 52, 48));
        Frame(dc, 20, 117, 374, 259, C(172, 150, 103), 2);
        RECT goalTitle{ 38, 126, 356, 160 };
        Text(dc, L"오늘의 첫걸음", goalTitle, 19, FW_BOLD, C(246, 221, 165), DT_SINGLELINE | DT_VCENTER | DT_LEFT);
        const wchar_t* goals[] = {
            L"강가 오두막 안에서 나루를 찾아 낚시를 배워보세요.",
            L"강이나 바다에서 첫 물고기를 잡으세요.",
            L"어물전 안에서 해온에게 물고기를 판매해보세요.",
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

        if (objectiveStep == 0)
        {
            EllipseFill(dc, kNaruHutX - 9, kNaruHutY - 144, kNaruHutX + 9, kNaruHutY - 126, C(247, 201, 91), C(112, 77, 46));
            RECT mark{ kNaruHutX - 8, kNaruHutY - 145, kNaruHutX + 8, kNaruHutY - 126 };
            Text(dc, L"!", mark, 16, FW_BOLD, C(73, 53, 37), DT_SINGLELINE | DT_VCENTER | DT_CENTER);
        }
        if (fishCount > 0 && objectiveStep == 2)
        {
            EllipseFill(dc, kMarketX - 9, kMarketY - 155, kMarketX + 9, kMarketY - 137, C(247, 201, 91), C(112, 77, 46));
            RECT mark{ kMarketX - 8, kMarketY - 156, kMarketX + 8, kMarketY - 137 };
            Text(dc, L"!", mark, 16, FW_BOLD, C(73, 53, 37), DT_SINGLELINE | DT_VCENTER | DT_CENTER);
        }
        DrawPlayer(dc, playerX, playerY, time);
        DrawHud(dc, season, shells, objectiveStep, fishCount);

        RECT controls{ 365, 674, 925, 708 };
        Fill(dc, 359, 671, 931, 711, C(34, 52, 51));
        Frame(dc, 359, 671, 931, 711, C(142, 156, 126), 1);
        Text(dc, L"WASD 이동   ·   클릭 낚시/건물 입장   ·   TAB 가방   ·   E 일시정지", controls,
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
        bool firstFishSold, bool decorBought, int gold)
    {
        DrawOrnatePanel(dc, RECT{ 28, 474, 1252, 697 }, C(43,60,54), C(231,190,125));

        const wchar_t* name = L"섬 사람";
        const wchar_t* message = L"";
        if (npc == WorldMode::Npc::Naru)
        {
            name = L"나루 · 강가 안내인";
            message = guideTalked
                ? L"물가를 클릭해 찌를 던져보세요. 입질이 오면 Space나 클릭으로 낚아채고, Space로 감으며 장력을 조절해요."
                : L"어서 와요! 이 섬의 물고기는 계절마다 달라요. 가까운 강이나 바다를 클릭해 낚싯대를 던져보세요.";
        }
        else if (npc == WorldMode::Npc::Haeon)
        {
            name = L"해온 · 시장 상인";
            if (fishCount > 0)
                message = L"물고기를 판매하고 골드를 받아가세요. 가구점에서 마음에 드는 집 꾸미기 상품도 고를 수 있어요.";
            else if (firstFishSold && !decorBought && gold < 145)
                message = L"물고기를 팔아 골드를 모았군요. 몇 마리 더 잡으면 첫 가구를 살 수 있어요.";
            else if (firstFishSold && !decorBought)
                message = L"물고기를 팔아 번 골드로 침대, 조명, 수족관 등 원하는 인테리어를 골라보세요.";
            else if (decorBought)
                message = L"마음에 드는 가구를 골랐군요. 골드를 모아 다른 색과 무늬도 구경해보세요.";
            else
            message = L"물고기를 사들이고 있어요. 판매도 하고, 방에 둘 가구와 소품도 직접 골라보세요.";
        }
        else if (npc == WorldMode::Npc::Dalsu)
        {
            name = L"달수 · 전 등대지기";
            message = L"낚싯대와 릴을 세 단계까지 손봐주지. 단단한 장비일수록 희귀한 물고기를 끌어올릴 가능성이 커진다네.";
        }

        RoundBox(dc,50,499,165,663,C(65,77,62),C(155,165,121),12,1);
        EllipseFill(dc,68,637,148,656,C(36,47,41),C(36,47,41));
        DrawNpcPortrait(dc,npc,108,650);
        RECT nameRect{ 197, 499, 1179, 539 };
        Text(dc, name, nameRect, 22, FW_BOLD, C(255, 224, 166), DT_SINGLELINE | DT_VCENTER | DT_LEFT);
        Line(dc,198,541,1174,541,C(144,143,102),1);
        RECT messageRect{ 198, 548, 1179, 614 };
        Text(dc, message, messageRect, 18, FW_NORMAL, C(229, 225, 197), DT_WORDBREAK | DT_LEFT | DT_VCENTER);

        const wchar_t* action = L"알겠어요";
        if (npc == WorldMode::Npc::Naru && !guideTalked)
            action = L"낚시 안내 듣기";
        else if (npc == WorldMode::Npc::Haeon)
            action = L"가구점 둘러보기";
        else if (npc == WorldMode::Npc::Dalsu)
            action = L"낚싯대 업그레이드";

        RoundBox(dc,771,624,1015,672,C(111,82,51),C(225,188,129),10,2);
        RECT actionRect{ 779, 626, 1008, 670 };
        Text(dc, action, actionRect, 16, FW_BOLD, C(255, 231, 183), DT_SINGLELINE | DT_VCENTER | DT_CENTER);
        RoundBox(dc,1032,624,1207,672,C(65,75,64),C(167,153,115),10,1);
        RECT closeRect{ 1038, 626, 1201, 670 };
        Text(dc, L"닫기", closeRect, 16, FW_BOLD, C(230, 223, 193), DT_SINGLELINE | DT_VCENTER | DT_CENTER);
    }

    void DrawInventory(HDC dc, const wchar_t* fishDisplayName, int fishCount, int gold,
        GameSeason season, const int* fruitCounts, int rodUpgradeLevel, int rareFishBonus,
        int rareBuffCatches, int lastFishRarity)
    {
        DrawOrnatePanel(dc, RECT{ 322, 137, 960, 580 }, C(43,60,54), C(231,190,125));
        RECT title{ 381, 163, 889, 215 };
        Text(dc, L"낚시 가방", title, 31, FW_BOLD, C(255, 227, 171), DT_SINGLELINE | DT_VCENTER | DT_CENTER);

        RoundBox(dc,764,164,917,207,C(72,78,56),C(207,174,119),9,1);
        RECT goldBadge{ 771,166,910,205 }; wchar_t goldText[32]{}; wsprintfW(goldText,L"%d G",gold);
        Text(dc,goldText,goldBadge,16,FW_BOLD,C(255,226,151),DT_SINGLELINE|DT_VCENTER|DT_CENTER);

        wchar_t buffText[128]{};
        const int rodRareBonus = RodRareBonus(rodUpgradeLevel);
        const int activeFruitBonus = rareBuffCatches > 0 ? rareFishBonus : 0;
        const int currentRareChance = 5 + rodRareBonus + activeFruitBonus;
        if (rareBuffCatches > 0)
            wsprintfW(buffText,L"희귀 확률 %d%%  ·  낚싯대 +%d%%p  ·  열매 +%d%%p (%d회)",
                currentRareChance,rodRareBonus,activeFruitBonus,rareBuffCatches);
        else
            wsprintfW(buffText,L"희귀 확률 %d%%  ·  낚싯대 +%d%%p  ·  열매를 클릭해 먹어보세요",
                currentRareChance,rodRareBonus);
        RECT buffRect{ 365, 211, 917, 235 };
        Text(dc,buffText,buffRect,12,FW_BOLD,rareBuffCatches>0?C(255,218,139):C(197,207,178),DT_SINGLELINE|DT_VCENTER|DT_CENTER);

        RoundBox(dc,381,237,535,390,C(75,76,61),C(172,153,111),10,1);
        const COLORREF rodColor = rodUpgradeLevel >= 3 ? C(215,190,120) :
            (rodUpgradeLevel == 2 ? C(94,159,157) :
                (rodUpgradeLevel == 1 ? C(182,149,91) : C(150,105,61)));
        Line(dc, 448, 261, 488, 292, rodColor, 4);
        Line(dc, 488, 292, 496, 356, C(227, 221, 187), 1);
        if (rodUpgradeLevel > 0)
            EllipseFill(dc,482,287,498,303,rodColor,C(226,204,147));
        RECT rod{ 389, 355, 527, 384 };
        Text(dc, RodName(rodUpgradeLevel), rod, 13, FW_BOLD, C(232, 222, 190), DT_SINGLELINE | DT_VCENTER | DT_CENTER);

        RoundBox(dc,559,237,713,390,C(75,76,61),C(172,153,111),10,1);
        Fill(dc, 600, 275, 674, 331, C(121, 91, 58));
        RECT journal{ 567, 355, 705, 384 };
        Text(dc, L"낚시 일지", journal, 15, FW_NORMAL, C(232, 222, 190), DT_SINGLELINE | DT_VCENTER | DT_CENTER);

        RoundBox(dc,737,237,891,390,C(75,76,61),C(172,153,111),10,1);
        if (fishCount > 0)
        {
            DrawFishIcon(dc, 790, 276, C(116, 186, 187));
            RECT fishName{ 744, 333, 884, 360 };
            Text(dc, fishDisplayName, fishName, 16, FW_BOLD, C(245, 228, 187), DT_SINGLELINE | DT_VCENTER | DT_CENTER);
            RECT fishCountRect{ 744, 359, 884, 384 };
            wchar_t count[64]{};
            wsprintfW(count, L"%s  ·  × %d", RarityLabel(lastFishRarity), fishCount);
            Text(dc, count, fishCountRect, 13, FW_BOLD, RarityColor(lastFishRarity), DT_SINGLELINE | DT_VCENTER | DT_CENTER);
        }
        else
        {
            RECT empty{ 744, 284, 884, 358 };
            Text(dc, L"아직 잡은 물고기가 없어요", empty, 15, FW_NORMAL, C(197, 204, 177), DT_WORDBREAK | DT_CENTER | DT_VCENTER);
        }

        for (int slot = 0; slot < 3; ++slot)
        {
            const int fruitIndex = FruitIndexForSeason(season, slot);
            const FruitInfo& fruit = kFruitCatalog[fruitIndex];
            const RECT bounds = FruitInventorySlotBounds(slot);
            const bool hasFruit = fruitCounts[fruitIndex] > 0;
            const COLORREF background = hasFruit ? C(71,79,58) : C(58,68,57);
            const COLORREF border = hasFruit ? FruitRarityColor(fruit.rarity) : C(117,130,103);
            RoundBox(dc,bounds.left,bounds.top,bounds.right,bounds.bottom,background,border,8,hasFruit?2:1);
            DrawBerryIcon(dc,bounds.left+18,bounds.top+27,fruit.berryColor,fruit.leafColor,1);
            RECT name{ bounds.left+35,bounds.top+4,bounds.right-4,bounds.top+23 };
            Text(dc,fruit.name,name,13,FW_BOLD,hasFruit?C(255,233,190):C(184,194,166),DT_SINGLELINE|DT_VCENTER|DT_LEFT);
            RECT rarity{ bounds.left+35,bounds.top+23,bounds.right-4,bounds.top+41 };
            wchar_t effect[48]{};
            wsprintfW(effect,L"%s · 희귀 +%d%%",FruitRarityLabel(fruit.rarity),fruit.rareFishBonus);
            Text(dc,effect,rarity,10,FW_BOLD,FruitRarityColor(fruit.rarity),DT_SINGLELINE|DT_VCENTER|DT_LEFT);
            RECT count{ bounds.left+35,bounds.top+41,bounds.right-4,bounds.bottom-3 };
            wchar_t countText[32]{};
            wsprintfW(countText,hasFruit?L"× %d  ·  클릭해 먹기":L"× 0  ·  채집 가능",fruitCounts[fruitIndex]);
            Text(dc,countText,count,10,FW_NORMAL,hasFruit?C(250,225,174):C(164,176,151),DT_SINGLELINE|DT_VCENTER|DT_LEFT);
        }

        RoundBox(dc,518,477,766,526,C(84,68,49),C(208,177,123),9,1);
        RECT close{ 525, 480, 759, 523 };
        Text(dc, L"닫기   ·   TAB", close, 17, FW_BOLD, C(247, 225, 184), DT_SINGLELINE | DT_VCENTER | DT_CENTER);
    }

    void DrawRodUpgrade(HDC dc, int gold, int upgradeLevel, int fruitBonus, int fruitBuffCatches)
    {
        const RECT panel = RodUpgradePanelBounds();
        DrawOrnatePanel(dc,panel,C(40,57,52),C(231,190,125));
        RECT title{ 222, 73, 762, 118 };
        Text(dc,L"달수의 낚싯대 작업대",title,29,FW_BOLD,C(255,227,171),DT_SINGLELINE|DT_VCENTER|DT_LEFT);
        RECT subtitle{ 225, 116, 795, 147 };
        Text(dc,L"골드를 내고 세 단계까지 순서대로 강화할 수 있어요",subtitle,14,FW_NORMAL,C(199,211,183),DT_SINGLELINE|DT_VCENTER|DT_LEFT);

        RoundBox(dc,833,83,1009,126,C(72,78,56),C(207,174,119),9,1);
        RECT goldBadge{ 840, 85, 1002, 124 };
        wchar_t goldText[32]{};
        wsprintfW(goldText,L"%d G",gold);
        Text(dc,goldText,goldBadge,17,FW_BOLD,C(255,226,151),DT_SINGLELINE|DT_VCENTER|DT_CENTER);
        const RECT close = RodUpgradeCloseBounds();
        RoundBox(dc,close.left,close.top,close.right,close.bottom,C(75,62,50),C(207,169,111),9,1);
        Text(dc,L"×",close,24,FW_BOLD,C(250,224,177),DT_SINGLELINE|DT_VCENTER|DT_CENTER);

        for (int stage = 0; stage < kRodUpgradeCount; ++stage)
        {
            const RodUpgradeInfo& upgrade = kRodUpgrades[stage];
            const RECT card = RodUpgradeCardBounds(stage);
            const bool purchased = stage < upgradeLevel;
            const bool nextUpgrade = stage == upgradeLevel;
            const COLORREF border = purchased ? C(129,174,131) : (nextUpgrade ? C(240,205,130) : C(116,132,108));
            const COLORREF background = purchased ? C(49,72,58) : (nextUpgrade ? C(70,76,56) : C(53,64,56));
            RoundBox(dc,card.left+3,card.top+4,card.right+3,card.bottom+4,C(29,40,38),C(29,40,38),10,1);
            RoundBox(dc,card.left,card.top,card.right,card.bottom,background,border,10,nextUpgrade?2:1);
            EllipseFill(dc,card.left+17,card.top+28,card.left+69,card.top+80,
                purchased?C(92,134,91):(nextUpgrade?C(153,113,58):C(77,91,76)),border);
            RECT levelMark{ card.left+20,card.top+30,card.left+66,card.top+78 };
            wchar_t levelText[8]{};
            wsprintfW(levelText,L"%d",stage+1);
            Text(dc,levelText,levelMark,23,FW_BOLD,C(255,232,184),DT_SINGLELINE|DT_VCENTER|DT_CENTER);

            RECT name{ card.left+84,card.top+10,card.right-220,card.top+37 };
            Text(dc,upgrade.name,name,19,FW_BOLD,C(255,230,183),DT_SINGLELINE|DT_VCENTER|DT_LEFT);
            RECT description{ card.left+84,card.top+38,card.right-220,card.top+65 };
            Text(dc,upgrade.description,description,13,FW_NORMAL,C(206,216,190),DT_SINGLELINE|DT_VCENTER|DT_LEFT);
            RECT bonus{ card.left+84,card.top+69,card.right-220,card.top+99 };
            wchar_t bonusText[80]{};
            wsprintfW(bonusText,L"희귀 물고기 확률 +%d%%p  ·  강화 후 누적 +%d%%p",
                upgrade.bonusPoints,RodRareBonus(stage+1));
            Text(dc,bonusText,bonus,13,FW_BOLD,C(239,205,132),DT_SINGLELINE|DT_VCENTER|DT_LEFT);

            const RECT button = RodUpgradeButtonBounds(stage);
            if (purchased)
            {
                RoundBox(dc,button.left,button.top,button.right,button.bottom,C(59,88,63),C(145,181,135),9,1);
                RECT status{button.left+4,button.top+3,button.right-4,button.bottom-3};
                Text(dc,stage==upgradeLevel-1?L"현재 장착 중":L"강화 완료",status,15,FW_BOLD,C(220,239,191),DT_SINGLELINE|DT_VCENTER|DT_CENTER);
            }
            else if (nextUpgrade)
            {
                const bool canAfford = gold >= upgrade.price;
                RoundBox(dc,button.left,button.top,button.right,button.bottom,
                    canAfford?C(128,91,51):C(75,72,59),canAfford?C(250,216,146):C(145,137,108),9,2);
                RECT buyLabel{button.left+4,button.top+3,button.right-4,button.bottom-3};
                wchar_t priceText[40]{};
                wsprintfW(priceText,canAfford?L"강화하기  ·  %d G":L"골드 부족  ·  %d G",upgrade.price);
                Text(dc,priceText,buyLabel,15,FW_BOLD,canAfford?C(255,236,193):C(184,184,161),DT_SINGLELINE|DT_VCENTER|DT_CENTER);
            }
            else
            {
                RoundBox(dc,button.left,button.top,button.right,button.bottom,C(56,66,57),C(104,120,98),9,1);
                RECT status{button.left+4,button.top+3,button.right-4,button.bottom-3};
                Text(dc,L"이전 단계 강화 필요",status,14,FW_NORMAL,C(169,181,155),DT_SINGLELINE|DT_VCENTER|DT_CENTER);
            }
        }

        const int rodBonus = RodRareBonus(upgradeLevel);
        const int activeFruitBonus = fruitBuffCatches>0?fruitBonus:0;
        const int currentChance = 5 + rodBonus + activeFruitBonus;
        RECT chance{ 226, 536, 1051, 572 };
        wchar_t chanceText[128]{};
        wsprintfW(chanceText,L"현재 희귀 물고기 확률 %d%%  =  기본 5%% + 낚싯대 %d%%p + 열매 %d%%p",
            currentChance,rodBonus,activeFruitBonus);
        Text(dc,chanceText,chance,15,FW_BOLD,C(255,222,151),DT_SINGLELINE|DT_VCENTER|DT_CENTER);
        RECT hint{ 226, 577, 1051, 612 };
        if (upgradeLevel >= kRodUpgradeCount)
            Text(dc,L"낚싯대 강화가 모두 끝났어요. 달수의 손질은 강과 바다, 모든 계절 낚시에 적용됩니다.",hint,13,FW_NORMAL,C(199,211,183),DT_SINGLELINE|DT_VCENTER|DT_CENTER);
        else
            Text(dc,L"업그레이드는 순서대로 구매하며, 열매 효과와 함께 적용됩니다.",hint,13,FW_NORMAL,C(199,211,183),DT_SINGLELINE|DT_VCENTER|DT_CENTER);
    }

    void DrawFurniturePreview(HDC dc, const HomeDecorItem& offer, int x, int y)
    {
        Fill(dc, x + 7, y + 67, x + 100, y + 77, C(40,47,42));
        Fill(dc, x + 3, y + 61, x + 105, y + 68, C(111,93,68));
        switch (offer.kind)
        {
        case HomeDecorKind::Bed:
            Fill(dc,x+15,y+14,x+87,y+58,offer.mainColor); Frame(dc,x+15,y+14,x+87,y+58,offer.trimColor,2);
            Fill(dc,x+22,y+28,x+83,y+57,offer.patternColor); Fill(dc,x+23,y+19,x+48,y+31,offer.trimColor);
            for(int i=0;i<4;++i) Fill(dc,x+50+i*8,y+34,x+54+i*8,y+54,offer.mainColor);
            Fill(dc,x+17,y+54,x+23,y+68,offer.trimColor); Fill(dc,x+80,y+54,x+86,y+68,offer.trimColor);
            break;
        case HomeDecorKind::Chair:
            Fill(dc,x+30,y+13,x+75,y+43,offer.mainColor); Frame(dc,x+30,y+13,x+75,y+43,offer.trimColor,2);
            Fill(dc,x+27,y+42,x+80,y+51,offer.trimColor); Fill(dc,x+31,y+50,x+37,y+68,offer.mainColor);
            Fill(dc,x+71,y+50,x+77,y+68,offer.mainColor); Fill(dc,x+25,y+16,x+31,y+47,offer.trimColor);
            for(int i=0;i<3;++i) Line(dc,x+39+i*10,y+18,x+39+i*10,y+37,offer.patternColor,2);
            break;
        case HomeDecorKind::Rug:
            Fill(dc,x+13,y+26,x+94,y+58,offer.mainColor); Frame(dc,x+13,y+26,x+94,y+58,offer.trimColor,3);
            Frame(dc,x+20,y+31,x+87,y+53,offer.patternColor,1);
            if(offer.pattern==1){ for(int i=0;i<5;++i) Line(dc,x+24+i*14,y+32,x+33+i*14,y+52,offer.trimColor,2); }
            else { for(int i=0;i<5;++i) Pixel(dc,x+25+i*13,y+38+(i%2)*7,6,offer.patternColor); }
            break;
        case HomeDecorKind::Wardrobe:
            Fill(dc,x+26,y+10,x+81,y+65,offer.mainColor); Frame(dc,x+26,y+10,x+81,y+65,offer.trimColor,3);
            Line(dc,x+53,y+13,x+53,y+62,offer.patternColor,2);
            Fill(dc,x+46,y+35,x+50,y+39,offer.trimColor); Fill(dc,x+57,y+35,x+61,y+39,offer.trimColor);
            for(int i=0;i<4;++i) Line(dc,x+31,y+17+i*10,x+48,y+17+i*10,offer.patternColor,1);
            break;
        case HomeDecorKind::Lamp:
        {
            EllipseFill(dc,x+21,y+6,x+88,y+61,C(109,105,72),C(109,105,72));
            Fill(dc,x+51,y+35,x+58,y+64,offer.trimColor); Fill(dc,x+38,y+61,x+71,y+67,offer.mainColor);
            POINT shade[]={{x+37,y+16},{x+72,y+16},{x+65,y+39},{x+44,y+39}};
            Poly(dc,shade,4,offer.mainColor,offer.trimColor);
            Fill(dc,x+47,y+20,x+62,y+33,offer.patternColor); Pixel(dc,x+54,y+45,5,offer.trimColor);
            break;
        }
        case HomeDecorKind::Aquarium:
            Fill(dc,x+16,y+17,x+91,y+61,C(40,105,127)); Frame(dc,x+16,y+17,x+91,y+61,offer.trimColor,3);
            Fill(dc,x+20,y+34,x+87,y+57,offer.mainColor); Fill(dc,x+22,y+30,x+86,y+34,offer.patternColor);
            Fill(dc,x+23,y+52,x+31,y+58,C(151,134,94)); Fill(dc,x+73,y+50,x+82,y+58,C(147,136,91));
            DrawFishIcon(dc,x+40,y+37,offer.patternColor); Line(dc,x+24,y+22,x+40,y+22,C(212,238,224),2);
            break;
        case HomeDecorKind::Table:
            Fill(dc,x+20,y+25,x+88,y+37,offer.mainColor); Frame(dc,x+20,y+25,x+88,y+37,offer.trimColor,2);
            Fill(dc,x+29,y+37,x+36,y+65,offer.trimColor); Fill(dc,x+72,y+37,x+79,y+65,offer.trimColor);
            for(int i=0;i<4;++i) Line(dc,x+26,y+28+i*2,x+82,y+28+i*2,offer.patternColor,1);
            Pixel(dc,x+47,y+16,7,offer.patternColor); Pixel(dc,x+62,y+18,5,offer.trimColor);
            break;
        case HomeDecorKind::WallArt:
            Fill(dc,x+23,y+8,x+84,y+61,offer.trimColor); Frame(dc,x+23,y+8,x+84,y+61,offer.patternColor,2);
            Fill(dc,x+29,y+14,x+78,y+55,offer.mainColor);
            if(offer.pattern==2){ EllipseFill(dc,x+43,y+20,x+68,y+45,offer.patternColor,offer.trimColor); Line(dc,x+55,y+47,x+55,y+54,offer.trimColor,2); }
            else { DrawFishIcon(dc,x+35,y+27,offer.patternColor); Pixel(dc,x+35,y+19,4,offer.trimColor); Pixel(dc,x+68,y+44,4,offer.trimColor); }
            break;
        case HomeDecorKind::Curtain:
            Fill(dc,x+18,y+14,x+91,y+19,offer.trimColor); Fill(dc,x+24,y+20,x+48,y+60,offer.mainColor);
            Fill(dc,x+63,y+20,x+86,y+60,offer.mainColor); Frame(dc,x+24,y+20,x+48,y+60,offer.trimColor,1);
            Frame(dc,x+63,y+20,x+86,y+60,offer.trimColor,1);
            for(int i=0;i<3;++i){ Pixel(dc,x+29+i*6,y+29+(i%2)*8,4,offer.patternColor); Pixel(dc,x+68+i*6,y+31+(i%2)*8,4,offer.patternColor); }
            break;
        case HomeDecorKind::Wallpaper:
            Fill(dc,x+15,y+13,x+90,y+59,offer.mainColor); Frame(dc,x+15,y+13,x+90,y+59,offer.trimColor,3);
            for(int i=0;i<4;++i) Line(dc,x+23+i*17,y+18,x+23+i*17,y+55,offer.patternColor,2);
            Pixel(dc,x+50,y+32,6,offer.trimColor); Pixel(dc,x+68,y+42,5,offer.trimColor);
            break;
        case HomeDecorKind::Flooring:
            Fill(dc,x+15,y+13,x+90,y+59,offer.mainColor); Frame(dc,x+15,y+13,x+90,y+59,offer.trimColor,3);
            for(int i=0;i<3;++i) Line(dc,x+17,y+24+i*12,x+88,y+24+i*12,offer.patternColor,2);
            Line(dc,x+48,y+14,x+48,y+58,offer.trimColor,1); Line(dc,x+70,y+26,x+70,y+46,offer.trimColor,1);
            break;
        }
    }

    void DrawShop(HDC dc, int gold, int fishCount, int fishSaleValue, int page, int selectedOffer, const int* owned)
    {
        RECT panel{ 190,58,1090,660 };
        DrawOrnatePanel(dc,panel,C(39,57,52),C(231,194,133));
        RECT title{ 227,76,510,123 };
        Text(dc,L"해온의 가구점",title,29,FW_BOLD,C(255,227,175),DT_SINGLELINE|DT_VCENTER|DT_LEFT);
        RECT subtitle{ 229,118,500,144 };
        Text(dc,L"가구와 벽지, 바닥재를 골라 집을 꾸며보세요",subtitle,13,FW_NORMAL,C(190,207,177),DT_SINGLELINE|DT_VCENTER|DT_LEFT);

        RoundBox(dc,520,101,556,141,C(91,73,52),C(220,184,124),9,1);
        RECT prev{ 520,101,556,141 }; Text(dc,L"‹",prev,26,FW_BOLD,C(255,230,183),DT_SINGLELINE|DT_VCENTER|DT_CENTER);
        RECT pageText{ 557,103,603,140 }; wchar_t pageCount[24]{}; wsprintfW(pageCount,L"%d / %d",page+1,kShopPageCount);
        Text(dc,pageCount,pageText,13,FW_BOLD,C(226,218,185),DT_SINGLELINE|DT_VCENTER|DT_CENTER);
        RoundBox(dc,604,101,640,141,C(91,73,52),C(220,184,124),9,1);
        RECT next{ 604,101,640,141 }; Text(dc,L"›",next,26,FW_BOLD,C(255,230,183),DT_SINGLELINE|DT_VCENTER|DT_CENTER);

        RoundBox(dc,660,96,777,144,C(69,77,57),C(207,172,111),10,1);
        RECT goldRect{ 669,98,768,141 }; wchar_t goldText[32]{}; wsprintfW(goldText,L"%d G",gold);
        Text(dc,goldText,goldRect,20,FW_BOLD,C(255,224,148),DT_SINGLELINE|DT_VCENTER|DT_CENTER);
        const RECT sellBounds=ShopSellBounds();
        RoundBox(dc,sellBounds.left,sellBounds.top,sellBounds.right,sellBounds.bottom,
            fishCount>0?C(102,89,53):C(66,70,59),fishCount>0?C(242,207,132):C(130,132,109),10,1);
        RECT sellText{ sellBounds.left+7,sellBounds.top+4,sellBounds.right-7,sellBounds.bottom-4 };
        wchar_t sellLabel[48]{}; wsprintfW(sellLabel,L"물고기 판매  +%d G",fishSaleValue);
        Text(dc,fishCount>0?sellLabel:L"물고기 없음",sellText,14,FW_BOLD,
            fishCount>0?C(255,231,170):C(172,180,157),DT_SINGLELINE|DT_VCENTER|DT_CENTER);
        const RECT closeBounds=ShopCloseBounds();
        RoundBox(dc,closeBounds.left,closeBounds.top,closeBounds.right,closeBounds.bottom,C(75,62,50),C(207,169,111),10,1);
        RECT closeText{ closeBounds.left,closeBounds.top,closeBounds.right,closeBounds.bottom };
        Text(dc,L"×",closeText,24,FW_BOLD,C(250,224,177),DT_SINGLELINE|DT_VCENTER|DT_CENTER);

        for(int slot=0;slot<kOffersPerPage;++slot)
        {
            const int offerIndex=page*kOffersPerPage+slot;
            if(offerIndex>=kDecorOfferCount)
                continue;
            const HomeDecorItem& offer=kDecorOffers[offerIndex];
            const RECT bounds=OfferBounds(slot);
            const bool selected=offerIndex==selectedOffer;
            RoundBox(dc,bounds.left+3,bounds.top+4,bounds.right+3,bounds.bottom+5,C(31,40,39),C(31,40,39),12,1);
            RoundBox(dc,bounds.left,bounds.top,bounds.right,bounds.bottom,
                selected?C(76,84,64):C(53,67,59),selected?C(248,211,137):C(135,151,116),12,selected?2:1);
            RoundBox(dc,bounds.left+8,bounds.top+8,bounds.left+117,bounds.bottom-8,C(70,78,64),C(126,142,111),8,1);
            DrawFurniturePreview(dc,offer,bounds.left+11,bounds.top+10);
            RECT category{ bounds.left+130,bounds.top+8,bounds.right-13,bounds.top+28 };
            Text(dc,offer.category,category,11,FW_BOLD,offer.trimColor,DT_SINGLELINE|DT_VCENTER|DT_LEFT);
            RECT name{ bounds.left+130,bounds.top+27,bounds.right-13,bounds.top+51 };
            Text(dc,offer.name,name,18,FW_BOLD,C(250,231,194),DT_SINGLELINE|DT_VCENTER|DT_LEFT);
            RECT style{ bounds.left+130,bounds.top+50,bounds.right-13,bounds.top+71 };
            Text(dc,offer.style,style,13,FW_NORMAL,C(199,211,183),DT_SINGLELINE|DT_VCENTER|DT_LEFT);
            RECT price{ bounds.left+130,bounds.top+72,bounds.right-15,bounds.bottom-7 };
            wchar_t priceText[40]{}; wsprintfW(priceText,L"%d G   ·   보유 %d개",offer.price,owned[offerIndex]);
            Text(dc,priceText,price,13,FW_BOLD,C(255,218,141),DT_SINGLELINE|DT_VCENTER|DT_LEFT);
            Line(dc,bounds.left+130,bounds.bottom-25,bounds.right-14,bounds.bottom-25,C(99,119,94),1);
        }

        const HomeDecorItem& offer=kDecorOffers[std::clamp(selectedOffer,0,kDecorOfferCount-1)];
        RoundBox(dc,218,498,1062,638,C(46,63,56),C(150,159,119),12,1);
        DrawFurniturePreview(dc,offer,234,520);
        RECT selectedTitle{ 355,508,858,538 };
        Text(dc,L"선택한 소품",selectedTitle,12,FW_BOLD,C(180,198,165),DT_SINGLELINE|DT_VCENTER|DT_LEFT);
        wchar_t variantTitle[96]{}; wsprintfW(variantTitle,L"%s · %s",offer.name,offer.style);
        RECT selectedName{ 355,532,861,562 };
        Text(dc,variantTitle,selectedName,19,FW_BOLD,C(255,229,181),DT_SINGLELINE|DT_VCENTER|DT_LEFT);
        RECT selectedNote{ 355,564,858,588 };
        Text(dc,offer.note,selectedNote,13,FW_NORMAL,C(210,215,186),DT_SINGLELINE|DT_VCENTER|DT_LEFT);
        RECT ownedLabel{ 355,590,858,618 };
        wchar_t ownedText[48]{}; wsprintfW(ownedText,L"%s · 현재 보유 %d개",offer.category,owned[selectedOffer]);
        Text(dc,ownedText,ownedLabel,12,FW_NORMAL,C(181,199,170),DT_SINGLELINE|DT_VCENTER|DT_LEFT);
        const RECT buyBounds=ShopBuyBounds();
        const bool canAfford=gold>=offer.price;
        RoundBox(dc,buyBounds.left,buyBounds.top,buyBounds.right,buyBounds.bottom,
            canAfford?C(128,91,51):C(75,72,59),canAfford?C(250,216,146):C(145,137,108),11,2);
        RECT buyLabel{ buyBounds.left+5,buyBounds.top+4,buyBounds.right-5,buyBounds.bottom-4 };
        Text(dc,canAfford?L"구매하기":L"골드 부족",buyLabel,18,FW_BOLD,
            canAfford?C(255,236,193):C(184,184,161),DT_SINGLELINE|DT_VCENTER|DT_CENTER);
    }

    void DrawOpenWorldMap(HDC dc, GameSeason season, float time, int playerX, int playerY,
        int fishCount, int objectiveStep, bool decorBought, int cameraX, int cameraY,
        const bool* fruitHarvested)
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

        for (int i = 0; i < kFruitPatchCount; ++i)
        {
            const FruitPatch& patch = kFruitPatches[i];
            if (patch.x < cameraX - 55 || patch.x > cameraX + kCanvasWidth + 55 ||
                patch.y < cameraY - 55 || patch.y > cameraY + kCanvasHeight + 55)
                continue;
            const FruitInfo& fruit = kFruitCatalog[FruitIndexForSeason(season, patch.fruitProfile)];
            const unsigned variation = static_cast<unsigned>(i * 977 + SeasonIndex(season) * 137);
            DrawFruitPatch(dc,patch.x,patch.y,fruit,fruitHarvested[i],variation);
            const int fruitDx = playerX - patch.x;
            const int fruitDy = playerY - patch.y;
            if (!fruitHarvested[i] && fruitDx*fruitDx + fruitDy*fruitDy <= 230*230)
                DrawNameTag(dc,patch.x,patch.y-54,L"클릭 수확",FruitRarityColor(fruit.rarity));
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
        const int homeDx = playerX - kHomeX;
        const int homeDy = playerY - (kHomeY + 54);
        if (homeDx*homeDx + homeDy*homeDy <= 250*250)
            DrawNameTag(dc,kHomeX,kHomeY-197,L"내 집 · 클릭해 입장",C(247,208,132));
        DrawNaruHut(dc, kNaruHutX, kNaruHutY, palette);
        DrawMarketAt(dc, kMarketX, kMarketY);
        DrawDalsuHouse(dc, kDalsuHouseX, kDalsuHouseY, palette);
        const int naruDoorDx=playerX-(kNaruHutX+40),naruDoorDy=playerY-(kNaruHutY+34);
        if(naruDoorDx*naruDoorDx+naruDoorDy*naruDoorDy<=250*250)
            DrawNameTag(dc,kNaruHutX+40,kNaruHutY-133,L"문 클릭 입장",C(205,207,145));
        const int haeonDoorDx=playerX-(kMarketX+5),haeonDoorDy=playerY-(kMarketY+43);
        if(haeonDoorDx*haeonDoorDx+haeonDoorDy*haeonDoorDy<=250*250)
            DrawNameTag(dc,kMarketX+5,kMarketY-151,L"문 클릭 입장",C(223,176,107));
        const int dalsuDoorDx=playerX-(kDalsuHouseX+38),dalsuDoorDy=playerY-(kDalsuHouseY+42);
        if(dalsuDoorDx*dalsuDoorDx+dalsuDoorDy*dalsuDoorDy<=250*250)
            DrawNameTag(dc,kDalsuHouseX+38,kDalsuHouseY-194,L"문 클릭 입장",C(158,186,208));
        DrawLighthouseAt(dc, kLighthouseX, kLighthouseY, palette);
        DrawDockAt(dc, 3150, 2060);

        const int dockX = RiverCenterAt(1510) - 165;
        Fill(dc, dockX - 10, 1472, dockX + 145, 1532, C(91,60,43));
        for (int i = 0; i < 7; ++i)
            Fill(dc, dockX - 5 + i * 21, 1477, dockX + 12 + i * 21, 1526, i % 2 ? C(168,121,76) : C(186,137,87));

        if (objectiveStep == 0)
        {
            EllipseFill(dc, kNaruHutX - 9, kNaruHutY - 144, kNaruHutX + 9, kNaruHutY - 126, C(247,201,91), C(112,77,46));
            RECT mark{ kNaruHutX - 8, kNaruHutY - 145, kNaruHutX + 8, kNaruHutY - 126 };
            Text(dc, L"!", mark, 16, FW_BOLD, C(73,53,37), DT_SINGLELINE | DT_VCENTER | DT_CENTER);
        }
        if (fishCount > 0 && objectiveStep == 2)
        {
            EllipseFill(dc, kMarketX - 9, kMarketY - 155, kMarketX + 9, kMarketY - 137, C(247,201,91), C(112,77,46));
            RECT mark{ kMarketX - 8, kMarketY - 156, kMarketX + 8, kMarketY - 137 };
            Text(dc, L"!", mark, 16, FW_BOLD, C(73,53,37), DT_SINGLELINE | DT_VCENTER | DT_CENTER);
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

    void DrawMapHouseIcon(HDC dc, int x, int y, int scale, COLORREF wall, COLORREF roof)
    {
        EllipseFill(dc,x-10*scale,y+5*scale,x+11*scale,y+10*scale,C(47,61,49),C(47,61,49));
        Fill(dc,x-7*scale,y-3*scale,x+7*scale,y+7*scale,wall);
        Frame(dc,x-7*scale,y-3*scale,x+7*scale,y+7*scale,C(54,57,47),std::max(1,scale/2));
        POINT roofShape[]={{x-10*scale,y-3*scale},{x,y-11*scale},{x+10*scale,y-3*scale},{x+7*scale,y-1*scale},{x,y-7*scale},{x-7*scale,y-1*scale}};
        Poly(dc,roofShape,6,roof,C(54,51,43));
        Fill(dc,x-2*scale,y+2*scale,x+2*scale,y+7*scale,C(94,66,47));
    }

    void DrawMapPersonIcon(HDC dc, int x, int y, int scale, COLORREF coat, COLORREF accent)
    {
        const int r=std::max(2,scale*8);
        EllipseFill(dc,x-r,y-r,x+r,y+r,C(41,52,47),C(235,222,183));
        EllipseFill(dc,x-scale*3,y-scale*6,x+scale*3,y,C(229,181,132),C(73,58,48));
        Fill(dc,x-scale*5,y+scale,x+scale*5,y+scale*7,coat);
        Fill(dc,x-scale*2,y+scale,x+scale*2,y+scale*7,accent);
    }

    void DrawMapFaceIcon(HDC dc, int x, int y, int scale, COLORREF skin, COLORREF hair, COLORREF trim)
    {
        const int r=std::max(3,scale*8);
        EllipseFill(dc,x-r,y-r,x+r,y+r,C(39,49,46),trim);
        EllipseFill(dc,x-scale*5,y-scale*5,x+scale*5,y+scale*6,skin,C(75,57,46));
        EllipseFill(dc,x-scale*6,y-scale*6,x+scale*6,y,C(54,48,40),hair);
        Fill(dc,x-scale*5,y-scale,x-scale*2,y+scale,hair);
        Fill(dc,x+scale*2,y-scale,x+scale*5,y+scale,hair);
        Pixel(dc,x-scale*2,y+scale*2,std::max(1,scale*2),C(54,48,43));
        Pixel(dc,x+scale*2,y+scale*2,std::max(1,scale*2),C(54,48,43));
        Pixel(dc,x,y+scale*4,std::max(1,scale*2),C(158,89,70));
    }

    void DrawMapMarketIcon(HDC dc, int x, int y, int scale)
    {
        EllipseFill(dc,x-12*scale,y+5*scale,x+13*scale,y+11*scale,C(47,60,49),C(47,60,49));
        Fill(dc,x-9*scale,y-4*scale,x+9*scale,y+7*scale,C(177,132,78));
        Frame(dc,x-9*scale,y-4*scale,x+9*scale,y+7*scale,C(61,53,43),std::max(1,scale/2));
        Fill(dc,x-12*scale,y-8*scale,x+12*scale,y-3*scale,C(67,82,70));
        for(int i=0;i<4;++i)
            Fill(dc,x-11*scale+i*6*scale,y-8*scale,x-6*scale+i*6*scale,y-3*scale,
                i%2?C(206,128,85):C(239,211,155));
        Fill(dc,x-2*scale,y+1*scale,x+2*scale,y+7*scale,C(92,61,44));
    }

    void DrawMapPlayerIcon(HDC dc, int x, int y, int scale)
    {
        const int r=std::max(3,scale*10);
        EllipseFill(dc,x-r,y-r,x+r,y+r,C(255,222,132),C(70,55,39));
        POINT pointer[]={{x,y-r+2},{x+r/2,y+r/3},{x,y+r/2},{x-r/2,y+r/3}};
        Poly(dc,pointer,4,C(255,247,209),C(83,66,43));
        Pixel(dc,x-1,y-1,3,C(218,142,65));
    }

    void DrawMiniMapPlayerMarker(HDC dc, int x, int y, float worldPerPixel)
    {
        const int radius=std::max(1,static_cast<int>(worldPerPixel*4.0f));
        const int outline=std::max(1,static_cast<int>(worldPerPixel*0.65f));
        HBRUSH oldBrush=static_cast<HBRUSH>(SelectObject(dc,GetStockObject(HOLLOW_BRUSH)));
        HPEN darkPen=CreatePen(PS_SOLID,outline*2,C(39,50,45));
        HGDIOBJ oldPen=SelectObject(dc,darkPen);
        Ellipse(dc,x-radius,y-radius,x+radius,y+radius);
        SelectObject(dc,oldPen);
        DeleteObject(darkPen);

        HPEN goldPen=CreatePen(PS_SOLID,outline,C(255,223,120));
        oldPen=SelectObject(dc,goldPen);
        Ellipse(dc,x-radius,y-radius,x+radius,y+radius);
        SelectObject(dc,oldPen);
        DeleteObject(goldPen);
        SelectObject(dc,oldBrush);

        const int tip=std::max(1,static_cast<int>(worldPerPixel*2.5f));
        POINT pointer[]={{x,y-tip},{x+tip/2,y+tip/2},{x,y+tip/4},{x-tip/2,y+tip/2}};
        Poly(dc,pointer,4,C(255,241,183),C(71,59,41));
    }

    void DrawMapGeography(HDC dc, RECT bounds, GameSeason season, float time,
        int playerX, int playerY, bool showLandmarks, bool followPlayer, bool compactOverview)
    {
        const WorldPalette palette=PaletteFor(season);
        const int boundsWidth=bounds.right-bounds.left;
        const int boundsHeight=bounds.bottom-bounds.top;
        constexpr int miniMapWorldWidth=2600;
        const int mapWindowWidth=followPlayer?miniMapWorldWidth:kWorldWidth;
        const int mapWindowHeight=followPlayer
            ? static_cast<int>(mapWindowWidth*boundsHeight/static_cast<float>(boundsWidth))
            : kWorldHeight;
        const float fit=followPlayer?1.0f:std::min(boundsWidth/static_cast<float>(kWorldWidth),boundsHeight/static_cast<float>(kWorldHeight));
        const int viewWidth=followPlayer?boundsWidth:static_cast<int>(kWorldWidth*fit);
        const int viewHeight=followPlayer?boundsHeight:static_cast<int>(kWorldHeight*fit);
        const int viewX=followPlayer?bounds.left:bounds.left+(boundsWidth-viewWidth)/2;
        const int viewY=followPlayer?bounds.top:bounds.top+(boundsHeight-viewHeight)/2;
        const int saved=SaveDC(dc);
        IntersectClipRect(dc,bounds.left,bounds.top,bounds.right,bounds.bottom);
        SetMapMode(dc,MM_ANISOTROPIC);
        SetWindowExtEx(dc,mapWindowWidth,mapWindowHeight,nullptr);
        SetViewportExtEx(dc,viewWidth,viewHeight,nullptr);
        SetViewportOrgEx(dc,viewX,viewY,nullptr);
        if(followPlayer)
            SetWindowOrgEx(dc,playerX-mapWindowWidth/2,playerY-mapWindowHeight/2,nullptr);

        Fill(dc,0,0,kWorldWidth,kWorldHeight,palette.water);
        POINT shore[]={{0,0},{3590,0},{3580,330},{3525,610},{3550,880},{3490,1120},
            {3540,1410},{3475,1670},{3500,1850},{3415,1935},{3360,2020},{3250,2075},
            {3070,2100},{2870,2075},{2670,2125},{2420,2085},{2200,2130},{1980,2090},
            {1750,2130},{1510,2085},{1280,2120},{1020,2075},{790,2125},{570,2080},
            {340,2110},{120,2070},{0,2080}};
        Poly(dc,shore,static_cast<int>(std::size(shore)),palette.sand,palette.sand);
        POINT island[]={{35,20},{3545,20},{3535,330},{3480,610},{3505,880},{3445,1120},
            {3495,1410},{3430,1650},{3450,1820},{3350,1900},{3300,1960},{3180,2000},
            {3020,2015},{2860,1995},{2660,2040},{2430,2005},{2210,2050},{1980,2015},
            {1750,2050},{1520,2010},{1290,2045},{1035,2005},{800,2050},{580,2010},
            {350,2040},{130,2005},{35,2010}};
        Poly(dc,island,static_cast<int>(std::size(island)),palette.grass,palette.grass);

        const POINT westRoad[]={{390,810},{720,840},{1050,855},{1330,905},{1580,1010},{1770,1160}};
        const POINT eastRoad[]={{1770,1160},{2080,1190},{2250,1270},{2460,1370},{2660,1260},{2780,1030},{2900,830},{3030,630}};
        const POINT northRoad[]={{570,790},{900,690},{1280,620},{1680,620},{2070,665},{2460,720},{2780,660},{3030,630}};
        const int roadWidth=showLandmarks?54:92;
        DrawRoad(dc,westRoad,static_cast<int>(std::size(westRoad)),palette.path,roadWidth);
        DrawRoad(dc,eastRoad,static_cast<int>(std::size(eastRoad)),palette.path,roadWidth);
        DrawRoad(dc,northRoad,static_cast<int>(std::size(northRoad)),palette.path,roadWidth);
        DrawRiver(dc,palette,time);

        // Forest patches read as textured green clearings without covering the route or water.
        for(const POINT grove : { POINT{410,350},POINT{850,365},POINT{1110,570},POINT{1270,1450},
            POINT{2340,430},POINT{2860,1180},POINT{3250,1280},POINT{900,1740} })
        {
            EllipseFill(dc,grove.x-155,grove.y-84,grove.x+155,grove.y+84,palette.tree,C(74,108,74));
            for(int leaf=0;leaf<5;++leaf)
                EllipseFill(dc,grove.x-120+leaf*52,grove.y-58+(leaf%2)*34,
                    grove.x-78+leaf*52,grove.y-17+(leaf%2)*34,palette.treeLight,palette.tree);
        }

        if(compactOverview)
        {
            const float worldPerPixel=mapWindowWidth/static_cast<float>(viewWidth);
            const int iconScale=std::max(1,static_cast<int>(worldPerPixel*0.55f+0.5f));
            // Draw the player marker first so a nearby home or destination stays readable.
            DrawMiniMapPlayerMarker(dc,playerX,playerY,worldPerPixel);
            DrawMapHouseIcon(dc,kHomeX,kHomeY,iconScale,C(224,176,111),C(116,79,55));
            DrawMapHouseIcon(dc,kNaruHutX,kNaruHutY,iconScale,C(142,188,170),C(67,95,83));
            DrawMapFaceIcon(dc,kNaruHutX+62,kNaruHutY+16,iconScale,C(226,178,130),C(80,66,52),C(91,163,155));
            DrawMapMarketIcon(dc,kMarketX,kMarketY,iconScale);
            DrawMapFaceIcon(dc,kMarketX+72,kMarketY+22,iconScale,C(238,196,151),C(153,93,63),C(213,154,105));
            DrawMapHouseIcon(dc,kDalsuHouseX,kDalsuHouseY,iconScale,C(182,159,117),C(74,86,91));
            DrawMapFaceIcon(dc,kDalsuHouseX+72,kDalsuHouseY+18,iconScale,C(225,178,137),C(58,61,67),C(91,126,157));
            const int s=iconScale;
            Fill(dc,kLighthouseX-2*s,kLighthouseY-8*s,kLighthouseX+2*s,kLighthouseY+5*s,C(226,211,173));
            POINT light[]={{kLighthouseX-5*s,kLighthouseY-6*s},{kLighthouseX,kLighthouseY-12*s},
                {kLighthouseX+5*s,kLighthouseY-6*s},{kLighthouseX+3*s,kLighthouseY-4*s},{kLighthouseX-3*s,kLighthouseY-4*s}};
            Poly(dc,light,5,C(233,218,174),C(79,76,62));
            EllipseFill(dc,kLighthouseX-2*s,kLighthouseY-10*s,kLighthouseX+2*s,kLighthouseY-6*s,C(255,224,136),C(100,82,51));
        }
        else if(showLandmarks || followPlayer)
        {
            const float worldPerPixel=mapWindowWidth/static_cast<float>(viewWidth);
            const int iconScale=std::max(1,static_cast<int>(worldPerPixel));
            DrawMapHouseIcon(dc,kHomeX,kHomeY,iconScale,C(224,176,111),C(116,79,55));
            DrawMapHouseIcon(dc,kNaruHutX,kNaruHutY,iconScale,C(142,188,170),C(67,95,83));
            DrawMapFaceIcon(dc,kNaruHutX+72,kNaruHutY+18,iconScale,C(226,178,130),C(80,66,52),C(91,163,155));
            DrawMapMarketIcon(dc,kMarketX,kMarketY,iconScale);
            DrawMapFaceIcon(dc,kMarketX+82,kMarketY+26,iconScale,C(238,196,151),C(153,93,63),C(213,154,105));
            DrawMapHouseIcon(dc,kDalsuHouseX,kDalsuHouseY,iconScale,C(182,159,117),C(74,86,91));
            DrawMapFaceIcon(dc,kDalsuHouseX+72,kDalsuHouseY+18,iconScale,C(225,178,137),C(58,61,67),C(91,126,157));
            const int s=iconScale;
            Fill(dc,kLighthouseX-2*s,kLighthouseY-8*s,kLighthouseX+2*s,kLighthouseY+5*s,C(226,211,173));
            POINT light[]={{kLighthouseX-5*s,kLighthouseY-6*s},{kLighthouseX,kLighthouseY-12*s},
                {kLighthouseX+5*s,kLighthouseY-6*s},{kLighthouseX+3*s,kLighthouseY-4*s},{kLighthouseX-3*s,kLighthouseY-4*s}};
            Poly(dc,light,5,C(233,218,174),C(79,76,62));
            EllipseFill(dc,kLighthouseX-2*s,kLighthouseY-10*s,kLighthouseX+2*s,kLighthouseY-6*s,C(255,224,136),C(100,82,51));
        }
        if(!compactOverview)
        {
            const float worldPerPixel=mapWindowWidth/static_cast<float>(viewWidth);
            const int playerScale=std::max(1,static_cast<int>((followPlayer?10.0f:20.0f)*worldPerPixel/16.0f));
            DrawMapPlayerIcon(dc,playerX,playerY,playerScale);
        }
        RestoreDC(dc,saved);
    }

    void DrawMapGeographyInPanel(HDC dc, RECT bounds, GameSeason season, float time,
        int playerX, int playerY, bool showLandmarks, bool followPlayer, bool compactOverview)
    {
        const int width = bounds.right - bounds.left;
        const int height = bounds.bottom - bounds.top;
        if (width <= 0 || height <= 0)
            return;

        HDC mapDc = CreateCompatibleDC(dc);
        if (!mapDc)
            return;
        HBITMAP mapBitmap = CreateCompatibleBitmap(dc, width, height);
        if (!mapBitmap)
        {
            DeleteDC(mapDc);
            return;
        }

        HGDIOBJ oldBitmap = SelectObject(mapDc, mapBitmap);
        SetMapMode(mapDc, MM_TEXT);
        SetViewportOrgEx(mapDc, 0, 0, nullptr);
        Fill(mapDc, 0, 0, width, height, PaletteFor(season).water);
        DrawMapGeography(mapDc, RECT{ 0, 0, width, height }, season, time,
            playerX, playerY, showLandmarks, followPlayer, compactOverview);

        SetMapMode(mapDc, MM_TEXT);
        SetViewportOrgEx(mapDc, 0, 0, nullptr);
        SetStretchBltMode(dc, COLORONCOLOR);
        StretchBlt(dc, bounds.left, bounds.top, width, height,
            mapDc, 0, 0, width, height, SRCCOPY);

        SelectObject(mapDc, oldBitmap);
        DeleteObject(mapBitmap);
        DeleteDC(mapDc);
    }

    void DrawMiniMap(HDC dc, GameSeason season, float time, int playerX, int playerY)
    {
        const RECT panel=MiniMapBounds();
        DrawOrnatePanel(dc,panel,C(43,59,53),C(226,189,128));
        const RECT area=MiniMapArea();
        RoundBox(dc,area.left,area.top,area.right,area.bottom,PaletteFor(season).water,C(210,188,137),8,1);
        DrawMapGeographyInPanel(dc,area,season,time,playerX,playerY,true,false,true);
    }

    void DrawWorldMapOverlay(HDC dc, GameSeason season, float time, int playerX, int playerY)
    {
        Fill(dc,0,0,kCanvasWidth,kCanvasHeight,C(20,31,34));
        for(int i=0;i<24;++i)
            Pixel(dc,35+(i*97)%1210,26+(i*53)%664,2+(i%2),i%3?C(62,83,75):C(132,112,76));
        const RECT panel=WorldMapPanel();
        DrawOrnatePanel(dc,panel,C(39,56,51),C(232,193,128));
        const RECT area=WorldMapArea();
        RoundBox(dc,area.left-4,area.top-4,area.right+4,area.bottom+4,C(57,66,55),C(178,157,112),10,1);
        RoundBox(dc,area.left,area.top,area.right,area.bottom,PaletteFor(season).water,C(210,188,137),7,1);
        DrawMapGeographyInPanel(dc,area,season,time,playerX,playerY,true,false,false);

        // Text-free compass rose and close glyph.
        const int cx=145,cy=62;
        POINT compass[]={{cx,cy-16},{cx+5,cy-3},{cx+16,cy},{cx+5,cy+4},
            {cx,cy+16},{cx-5,cy+4},{cx-16,cy},{cx-5,cy-3}};
        Poly(dc,compass,8,C(220,193,139),C(79,74,57));
        Pixel(dc,cx-2,cy-2,5,C(49,68,61));
        const RECT close=WorldMapClose();
        RoundBox(dc,close.left,close.top,close.right,close.bottom,C(76,63,51),C(219,180,120),10,1);
        Line(dc,close.left+17,close.top+17,close.right-17,close.bottom-17,C(250,224,177),3);
        Line(dc,close.right-17,close.top+17,close.left+17,close.bottom-17,C(250,224,177),3);
    }

    void DrawFishingScene(HDC dc, GameSeason season, WorldMode::WaterZone zone, float time,
        WorldMode::FishingState state, float timer, float fishProgress, float lineTension,
        bool reeling, float surgeSeconds, float clickPulse, const wchar_t* fishName, int fishRarity)
    {
        const WorldPalette palette=PaletteFor(season);
        const bool winter=season==GameSeason::Winter;
        const bool spring=season==GameSeason::Spring;
        const int horizon=214;

        // Layered sky and far shore give the fishing view its own close, cinematic framing.
        Fill(dc,0,0,kCanvasWidth,horizon,C(108,183,204));
        Fill(dc,0,0,kCanvasWidth,58,C(139,204,215));
        Fill(dc,0,58,kCanvasWidth,125,C(117,184,207));
        Fill(dc,0,125,kCanvasWidth,horizon,C(95,157,187));
        EllipseFill(dc,1000,67,1114,181,spring?C(255,225,172):C(255,220,157),C(243,213,156));
        EllipseFill(dc,1016,82,1099,166,C(255,235,187),C(255,235,187));
        for(int i=0;i<7;++i)
        {
            const int x=(i*211+static_cast<int>(time*9.0f))%1450-100;
            const int y=45+(i*47)%100;
            Fill(dc,x,y,x+67,y+7,C(200,224,217));
            Fill(dc,x+18,y-7,x+91,y,C(200,224,217));
        }
        POINT farIsland[]={{0,173},{68,151},{134,135},{197,144},{267,170},{331,179},{390,166},{454,183},{0,216}};
        Poly(dc,farIsland,static_cast<int>(std::size(farIsland)),C(93,135,126),C(93,135,126));
        POINT farIslandLight[]={{0,183},{68,161},{134,145},{197,154},{267,180},{331,189},{390,176},{454,193},{0,216}};
        Poly(dc,farIslandLight,static_cast<int>(std::size(farIslandLight)),palette.tree,C(79,121,114));
        Fill(dc,0,horizon,kCanvasWidth,kCanvasHeight,palette.water);
        Fill(dc,0,horizon,kCanvasWidth,286,C(43,127,153));
        Fill(dc,0,286,kCanvasWidth,410,C(26,105,136));
        Fill(dc,0,410,kCanvasWidth,550,C(19,88,120));
        Fill(dc,0,550,kCanvasWidth,kCanvasHeight,C(16,72,101));

        for(int row=0;row<21;++row)
        {
            const int y=231+row*24;
            const int offset=static_cast<int>(time*(row%2?22.0f:-16.0f));
            const int length=34+(row*19)%73;
            for(int i=0;i<5;++i)
            {
                const int x=(i*287+row*97+offset+1600)%1450-80;
                const COLORREF shimmer=(row+i)%4==0?C(198,228,209):(row%3==0?palette.wave:C(65,151,164));
                Fill(dc,x,y+(i%2)*5,x+length,y+(i%2)*5+3+(row%3==0),shimmer);
            }
        }
        for(int i=0;i<13;++i)
        {
            const int x=812+i*30+static_cast<int>(std::sin(time*1.7f+i)*9.0f);
            const int y=184+i%3*3;
            Fill(dc,x,y,x+19,y+2,C(226,237,212));
        }
        if(zone==WorldMode::WaterZone::River)
        {
            POINT farBank[]={{1280,196},{1038,200},{988,218},{1001,261},{1048,304},{1062,354},
                {1101,402},{1147,469},{1207,527},{1280,553}};
            Poly(dc,farBank,static_cast<int>(std::size(farBank)),palette.grass,C(80,117,89));
            for(int i=0;i<5;++i)
            {
                const int x=1048+i*50;
                const int y=230+(i%2)*28;
                EllipseFill(dc,x-28,y-25,x+27,y+18,palette.tree,C(65,105,77));
                EllipseFill(dc,x-12,y-39,x+32,y+5,palette.treeLight,palette.tree);
                Fill(dc,x-4,y+7,x+5,y+33,C(106,82,54));
            }
            Line(dc,1000,263,1048,307,C(210,197,148),4);
            Line(dc,1048,307,1062,354,C(210,197,148),4);
        }

        // A low rocky bank on the left anchors the player while the water fills the view.
        POINT cliff[]={{0,211},{67,245},{104,311},{125,371},{182,420},{198,494},{266,546},{337,602},{422,720},{0,720}};
        Poly(dc,cliff,static_cast<int>(std::size(cliff)),C(73,91,94),C(46,63,69));
        POINT cliffShade[]={{0,324},{65,350},{97,407},{146,444},{167,514},{237,562},{293,630},{342,720},{0,720}};
        Poly(dc,cliffShade,static_cast<int>(std::size(cliffShade)),C(59,75,77),C(59,75,77));
        for(int i=0;i<15;++i)
        {
            const int x=24+(i*53)%335;
            const int y=274+(i*61)%360;
            Fill(dc,x,y,x+18+(i%3)*9,y+4+(i%2)*3,i%2?C(117,129,117):C(99,114,111));
            if(i%3==0) Pixel(dc,x+5,y-4,5,C(156,158,133));
        }
        POINT shore[]={{0,555},{73,526},{151,523},{218,541},{283,566},{344,601},{407,652},{473,720},{0,720}};
        Poly(dc,shore,static_cast<int>(std::size(shore)),palette.sand,C(171,148,111));
        POINT wetShore[]={{252,548},{309,560},{365,581},{424,617},{481,666},{532,720},{459,720},{400,655},{338,607},{281,574}};
        Poly(dc,wetShore,static_cast<int>(std::size(wetShore)),C(165,182,158),C(165,182,158));
        for(int i=0;i<22;++i)
        {
            const int x=17+i*19;
            const int y=555+(i*17)%107;
            if(x<335-(y-555)/2)
                Pixel(dc,x,y,4+(i%3),i%4==0?C(237,215,165):C(124,130,111));
        }

        // Seasonal details keep the fishing close-up consistent with the island.
        if(winter)
        {
            Fill(dc,0,534,198,544,palette.snow);
            for(int i=0;i<20;++i)
            {
                const int x=(i*173+static_cast<int>(time*18.0f))%kCanvasWidth;
                const int y=72+(i*83+static_cast<int>(time*27.0f))%540;
                Pixel(dc,x,y,3+(i%2),palette.snow);
            }
        }
        else if(spring || season==GameSeason::Autumn)
        {
            const COLORREF petal=spring?palette.flower:C(219,132,60);
            for(int i=0;i<17;++i)
            {
                const int x=(i*137+static_cast<int>(time*(spring?17.0f:12.0f)))%kCanvasWidth;
                const int y=91+(i*71+static_cast<int>(time*18.0f))%500;
                Pixel(dc,x,y,4,petal);
            }
        }
        for(int i=0;i<6;++i)
        {
            const int x=1120+i*24;
            const int sway=static_cast<int>(std::sin(time*2.0f+i)*5.0f);
            Line(dc,x,647,x-7+sway,583-(i%3)*14,C(58,113,81),4);
            Pixel(dc,x-11+sway,581-(i%3)*14,6,palette.grassLight);
        }

        // Player silhouette, reel and a flexing rod are drawn large for the fishing scene.
        const int playerX=226;
        const int groundY=680;
        EllipseFill(dc,146,657,310,692,C(39,59,58),C(39,59,58));
        Fill(dc,playerX-31,groundY-66,playerX-5,groundY-4,C(60,67,78));
        Fill(dc,playerX+7,groundY-66,playerX+34,groundY-4,C(60,67,78));
        Fill(dc,playerX-42,groundY-10,playerX-2,groundY,C(61,48,43));
        Fill(dc,playerX+1,groundY-10,playerX+44,groundY,C(61,48,43));
        Fill(dc,playerX-43,groundY-155,playerX+43,groundY-61,C(48,82,91));
        Fill(dc,playerX-37,groundY-150,playerX+37,groundY-68,C(78,132,145));
        Fill(dc,playerX-16,groundY-152,playerX+15,groundY-69,C(233,214,168));
        Fill(dc,playerX-54,groundY-143,playerX-42,groundY-92,C(228,174,125));
        Fill(dc,playerX+43,groundY-144,playerX+57,groundY-105,C(228,174,125));
        Fill(dc,playerX+40,groundY-121,playerX+58,groundY-103,C(233,181,131));
        Fill(dc,playerX-28,groundY-213,playerX+29,groundY-151,C(228,177,132));
        Fill(dc,playerX-35,groundY-216,playerX+31,groundY-197,C(78,56,45));
        Fill(dc,playerX-30,groundY-199,playerX-19,groundY-163,C(65,48,43));
        Fill(dc,playerX+18,groundY-198,playerX+30,groundY-160,C(65,48,43));
        Fill(dc,playerX-35,groundY-158,playerX+34,groundY-146,C(192,147,91));
        Fill(dc,playerX-47,groundY-139,playerX-36,groundY-100,C(192,147,91));
        Fill(dc,playerX+41,groundY-106,playerX+58,groundY-91,C(233,181,131));

        const int bend=static_cast<int>(std::clamp(lineTension,0.0f,100.0f)*0.72f);
        POINT rod[]={{playerX+52,groundY-111},{330,493},{414,409},{514,326},{625,255},{741,207},{844-bend/3,195+bend}};
        DrawRoad(dc,rod,static_cast<int>(std::size(rod)),C(45,48,45),13);
        DrawRoad(dc,rod,static_cast<int>(std::size(rod)),C(172,119,66),7);
        for(int i=1;i<6;++i)
        {
            const POINT p=rod[i];
            EllipseFill(dc,p.x-5,p.y-5,p.x+5,p.y+5,C(202,168,104),C(62,56,46));
        }
        EllipseFill(dc,playerX+42,groundY-122,playerX+76,groundY-89,C(91,68,45),C(39,46,44));
        EllipseFill(dc,playerX+50,groundY-115,playerX+68,groundY-97,C(166,129,83),C(83,66,45));

        const int bobberX=966-static_cast<int>(fishProgress*1.7f);
        const int bobberY=322+static_cast<int>(std::sin(time*3.4f)*5.0f)+(surgeSeconds>0.0f?12:0);
        const POINT line[]={{rod[6].x,rod[6].y},{bobberX-37,bobberY-48},{bobberX,bobberY}};
        DrawRoad(dc,line,3,C(220,225,196),2);
        if(state==WorldMode::FishingState::Bite)
        {
            const int ring=23+static_cast<int>((std::sin(time*11.0f)+1.0f)*9.0f);
            EllipseFill(dc,bobberX-ring,bobberY-ring/2,bobberX+ring,bobberY+ring/2,C(30,112,139),C(129,225,218));
            EllipseFill(dc,bobberX-8,bobberY-15,bobberX+9,bobberY+3,C(246,112,79),C(66,75,68));
        }
        else
        {
            EllipseFill(dc,bobberX-7,bobberY-9,bobberX+8,bobberY+9,C(236,105,76),C(54,67,65));
            Fill(dc,bobberX-5,bobberY-10,bobberX+6,bobberY-2,C(243,225,180));
            Line(dc,bobberX,bobberY+8,bobberX-2,bobberY+21,C(67,85,80),2);
            if(state==WorldMode::FishingState::Waiting && clickPulse>0.0f)
            {
                const int ripple=14+static_cast<int>((0.48f-clickPulse)*38.0f);
                Line(dc,bobberX-ripple-11,bobberY+14,bobberX-ripple+3,bobberY+14,C(171,224,207),2);
                Line(dc,bobberX+ripple-3,bobberY+14,bobberX+ripple+11,bobberY+14,C(171,224,207),2);
            }
        }

        if(state==WorldMode::FishingState::Fighting || state==WorldMode::FishingState::Caught)
        {
            const int fishX=std::max(475,1010-static_cast<int>(fishProgress*4.1f));
            const int fishY=438+static_cast<int>(std::sin(time*4.0f)*13.0f)+(surgeSeconds>0.0f?18:0);
            POINT tail[]={{fishX+31,fishY},{fishX+56,fishY-20},{fishX+56,fishY+20}};
            Poly(dc,tail,3,C(46,87,108),C(34,65,82));
            POINT fish[]={{fishX-42,fishY},{fishX-25,fishY-17},{fishX+14,fishY-19},{fishX+39,fishY-6},
                {fishX+39,fishY+7},{fishX+13,fishY+19},{fishX-25,fishY+17}};
            Poly(dc,fish,7,C(77,128,144),C(34,65,82));
            Pixel(dc,fishX-22,fishY-5,5,C(230,218,170));
            for(int i=0;i<4;++i)
                Fill(dc,fishX-8+i*9,fishY-11,fishX-4+i*9,fishY-4,C(149,184,179));
            if(surgeSeconds>0.0f)
            {
                EllipseFill(dc,fishX-39,fishY-32,fishX+42,fishY-26,C(182,222,205),C(182,222,205));
                EllipseFill(dc,fishX-26,fishY+28,fishX+48,fishY+33,C(182,222,205),C(182,222,205));
            }
        }

        // Tension meter with a readable safe zone and a separate catch-progress bar.
        DrawOrnatePanel(dc,RECT{28,242,126,557},C(39,56,52),C(216,185,126));
        RECT tensionLabel{39,251,115,282};
        Text(dc,L"줄 장력",tensionLabel,15,FW_BOLD,C(255,229,179),DT_SINGLELINE|DT_VCENTER|DT_CENTER);
        const RECT gauge{57,292,97,520};
        Fill(dc,gauge.left,gauge.top,gauge.right,gauge.bottom,C(23,38,39));
        const int gaugeHeight=gauge.bottom-gauge.top;
        const int safeTop=gauge.bottom-static_cast<int>(gaugeHeight*0.70f);
        const int safeBottom=gauge.bottom-static_cast<int>(gaugeHeight*0.28f);
        Fill(dc,gauge.left+3,safeTop,gauge.right-3,safeBottom,C(56,97,71));
        const int tensionHeight=static_cast<int>(gaugeHeight*std::clamp(lineTension,0.0f,100.0f)/100.0f);
        const COLORREF tensionColor=lineTension>76.0f?C(203,78,62):(lineTension>=28.0f?C(119,192,116):C(220,178,88));
        Fill(dc,gauge.left+5,gauge.bottom-tensionHeight,gauge.right-5,gauge.bottom-3,tensionColor);
        Frame(dc,gauge.left,gauge.top,gauge.right,gauge.bottom,C(226,196,137),2);
        Line(dc,gauge.left-4,safeTop,gauge.right+4,safeTop,C(177,212,146),2);
        Line(dc,gauge.left-4,safeBottom,gauge.right+4,safeBottom,C(177,212,146),2);
        RECT dragLabel{39,526,115,550};
        Text(dc,lineTension>76.0f?L"줄 풀기!":(reeling?L"감는 중":L"안정 구간"),dragLabel,12,FW_BOLD,
            lineTension>76.0f?C(255,149,117):C(218,222,185),DT_SINGLELINE|DT_VCENTER|DT_CENTER);

        DrawOrnatePanel(dc,RECT{329,22,951,111},C(38,55,53),C(224,188,127));
        RECT catchTitle{356,31,714,61};
        const wchar_t* fishingTitle=state==WorldMode::FishingState::Waiting?L"입질을 기다리는 중":
            (state==WorldMode::FishingState::Bite?L"입질! 지금 낚아채세요":
                (state==WorldMode::FishingState::Caught?L"포획 완료":L"물고기와 버티기"));
        Text(dc,fishingTitle,catchTitle,18,FW_BOLD,C(255,227,170),DT_SINGLELINE|DT_VCENTER|DT_LEFT);
        RECT zoneLabel{716,32,923,59};
        Text(dc,zone==WorldMode::WaterZone::River?L"강 낚시":L"바다 낚시",zoneLabel,14,FW_BOLD,C(192,218,199),DT_SINGLELINE|DT_VCENTER|DT_RIGHT);
        const RECT progressBar{359,69,921,94};
        RoundBox(dc,progressBar.left,progressBar.top,progressBar.right,progressBar.bottom,C(23,37,38),C(164,148,105),8,1);
        const int progressWidth=static_cast<int>((progressBar.right-progressBar.left-6)*std::clamp(fishProgress,0.0f,100.0f)/100.0f);
        if(progressWidth>0)
            RoundBox(dc,progressBar.left+3,progressBar.top+3,progressBar.left+3+progressWidth,progressBar.bottom-3,C(202,158,76),C(240,211,133),6,1);
        const int fishMarker=progressBar.left+3+progressWidth;
        EllipseFill(dc,fishMarker-9,progressBar.top-3,fishMarker+9,progressBar.bottom+3,C(91,147,156),C(239,222,169));
        RECT hintPanel{358,616,1252,697};
        DrawOrnatePanel(dc,hintPanel,C(40,56,52),C(225,188,126));
        RECT sceneStatus{380,627,1230,655};
        RECT sceneHint{380,657,1230,687};
        if(state==WorldMode::FishingState::Waiting)
        {
            Text(dc,L"고요한 물결 사이로 찌가 떠 있어요",sceneStatus,19,FW_BOLD,C(255,230,180),DT_SINGLELINE|DT_VCENTER|DT_CENTER);
            Text(dc,L"마우스 클릭 또는 Space로 미끼를 살짝 움직여 입질을 기다려요",sceneHint,14,FW_NORMAL,C(206,219,191),DT_SINGLELINE|DT_VCENTER|DT_CENTER);
            const int waitDots=1+static_cast<int>(time*2.0f)%3;
            for(int i=0;i<waitDots;++i) Pixel(dc,617+i*18,584,7,C(244,222,169));
            (void)timer;
        }
        else if(state==WorldMode::FishingState::Bite)
        {
            Text(dc,L"입질! 지금 Space 또는 마우스 클릭!",sceneStatus,21,FW_BOLD,C(255,215,126),DT_SINGLELINE|DT_VCENTER|DT_CENTER);
            Text(dc,L"물고기가 미끼를 물었어요. 빠르게 낚아채세요!",sceneHint,15,FW_NORMAL,C(235,222,184),DT_SINGLELINE|DT_VCENTER|DT_CENTER);
            const int beat=static_cast<int>((1.9f-std::clamp(timer,0.0f,1.9f))*10.0f);
            RoundBox(dc,543,580,737,590,C(34,45,43),C(188,159,109),6,1);
            RoundBox(dc,546,583,546+static_cast<int>(188*std::clamp(timer/1.9f,0.0f,1.0f)),587,
                beat%2?C(230,139,72):C(246,198,103),C(230,139,72),4,1);
        }
        else if(state==WorldMode::FishingState::Fighting)
        {
            Text(dc,L"Space를 누르고 감기 · 장력이 차면 놓기",sceneStatus,18,FW_BOLD,C(255,230,180),DT_SINGLELINE|DT_VCENTER|DT_CENTER);
            Text(dc,L"마우스 클릭은 강하게 당기는 펌프예요 · 초록 구간에서 누르면 더 잘 끌려와요",sceneHint,13,FW_NORMAL,C(206,219,191),DT_SINGLELINE|DT_VCENTER|DT_CENTER);
            if(clickPulse>0.0f)
                EllipseFill(dc,playerX+67,groundY-120,playerX+87,groundY-100,C(250,220,145),C(250,220,145));
        }
        else
        {
            Text(dc,L"낚시 성공!",sceneStatus,22,FW_BOLD,C(255,225,151),DT_SINGLELINE|DT_VCENTER|DT_CENTER);
            wchar_t result[128]{};
            wsprintfW(result,L"%s  ·  %s 물고기",fishName?fishName:L"물고기",RarityLabel(fishRarity));
            Text(dc,result,sceneHint,17,FW_BOLD,RarityColor(fishRarity),DT_SINGLELINE|DT_VCENTER|DT_CENTER);
            EllipseFill(dc,588,548,692,610,C(240,201,125),C(81,73,52));
            POINT rewardFish[]={{601,579},{615,563},{657,563},{679,579},{657,595},{615,595}};
            Poly(dc,rewardFish,6,C(68,119,138),C(49,70,70));
            POINT rewardTail[]={{677,579},{690,565},{690,593}};
            Poly(dc,rewardTail,3,C(68,119,138),C(49,70,70));
        }
        if(state==WorldMode::FishingState::Fighting && lineTension>76.0f)
        {
            RECT danger{1001,210,1235,264};
            RoundBox(dc,danger.left,danger.top,danger.right,danger.bottom,C(113,53,43),C(236,153,109),12,2);
            Text(dc,L"장력이 높아요! Space를 놓으세요",danger,15,FW_BOLD,C(255,227,177),DT_SINGLELINE|DT_VCENTER|DT_CENTER);
        }
    }

    void DrawWorldControls(HDC dc)
    {
        RECT controls{ 365,674,925,708 };
        RoundBox(dc,359,671,931,711,C(34,52,51),C(142,156,126),12,1);
        Text(dc,L"WASD 이동  ·  마우스 클릭 낚시/건물 입장  ·  TAB 가방  ·  E 일시정지",controls,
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

    void DrawOpenWorldHud(HDC dc, GameSeason season, int gold, int objectiveStep, int fishCount, int playerX, int playerY)
    {
        DrawOrnatePanel(dc,RECT{18,9,370,95},C(43,63,56),C(224,187,126));
        RECT title{ 44,19,344,51 };
        Text(dc,L"물비늘 섬",title,23,FW_BOLD,C(255,228,176),DT_SINGLELINE|DT_VCENTER|DT_LEFT);
        RECT seasonLabel{ 45,52,180,77 };
        Text(dc,SeasonLabel(season),seasonLabel,15,FW_BOLD,C(202,222,181),DT_SINGLELINE|DT_VCENTER|DT_LEFT);
        RECT fishLabel{ 190,52,338,77 };
        wchar_t fishText[40]{};
        wsprintfW(fishText,L"물고기 %d마리",fishCount);
        Text(dc,fishText,fishLabel,14,FW_NORMAL,C(222,224,194),DT_SINGLELINE|DT_VCENTER|DT_RIGHT);

        RoundBox(dc,1052,15,1253,70,C(43,57,52),C(196,163,109),12,1);
        EllipseFill(dc,1067,30,1090,53,C(242,196,95),C(118,91,55));
        RECT money{ 1097,20,1242,64 };
        wchar_t amount[40]{};
        wsprintfW(amount,L"%d 골드",gold);
        Text(dc,amount,money,18,FW_BOLD,C(255,229,168),DT_SINGLELINE|DT_VCENTER|DT_LEFT);

        DrawOrnatePanel(dc,RECT{19,111,383,264},C(39,57,51),C(172,150,103));
        RECT header{ 37,120,360,153 };
        Text(dc,L"오늘의 여정",header,19,FW_BOLD,C(246,221,165),DT_SINGLELINE|DT_VCENTER|DT_LEFT);
        const wchar_t* goals[] = {
            L"강가 오두막 안에서 나루를 찾아 낚시를 배워보세요.",
            L"강이나 바닷가로 가서 물을 클릭해 낚싯대를 던져보세요.",
            L"섬 반대편 어물전 안에서 해온에게 물고기를 판매하세요.",
            L"골드를 모아 가구점에서 마음에 드는 소품을 구매하세요.",
            L"물길과 해안선을 따라 섬을 자유롭게 탐험해보세요."
        };
        RECT goal{ 37,158,362,226 };
        Text(dc,goals[std::clamp(objectiveStep,0,4)],goal,16,FW_NORMAL,C(223,224,193),DT_WORDBREAK|DT_LEFT|DT_VCENTER);

        if (objectiveStep < 4)
        {
            int targetX = kNaruHutX+40, targetY = kNaruHutY+34;
            if (objectiveStep == 1) { targetX = RiverCenterAt(1120); targetY = 1120; }
            else if (objectiveStep == 2 || objectiveStep == 3) { targetX = kMarketX+5; targetY = kMarketY+43; }
            const int dx = targetX - playerX;
            const int dy = targetY - playerY;
            const int distance = static_cast<int>(std::sqrt(static_cast<double>(dx * dx + dy * dy)));
            wchar_t distanceText[64]{};
            const wchar_t* destination = objectiveStep == 0 ? L"나루의 오두막" : (objectiveStep == 1 ? L"강가" : L"해온의 어물전");
            wsprintfW(distanceText,L"목표: %s · 약 %dm",destination,distance);
            RECT target{ 37,229,362,257 };
            Text(dc,distanceText,target,13,FW_BOLD,C(191,213,174),DT_SINGLELINE|DT_VCENTER|DT_LEFT);
        }
    }

    void DrawPause(HDC dc,bool saveFailed)
    {
        DrawOrnatePanel(dc,RECT{378,175,902,537},C(43,60,54),C(231,190,125));
        RECT title{ 424, 205, 862, 266 };
        Text(dc, L"잠시 쉬어가기", title, 35, FW_BOLD, C(255, 226, 171), DT_SINGLELINE | DT_VCENTER | DT_CENTER);
        Line(dc,433,270,847,270,C(151,136,96),1);
        RECT controls{ 423, 283, 865, 359 };
        Text(dc, L"WASD  이동\n마우스  낚시와 건물 입장\nTAB  인벤토리", controls, 18, FW_NORMAL,
            C(224, 222, 190), DT_LEFT | DT_WORDBREAK | DT_CENTER);
        RoundBox(dc,421,417,627,481,C(107,83,52),C(229,190,128),12,2);
        RECT resume{ 428, 420, 620, 478 };
        Text(dc, L"계속하기", resume, 19, FW_BOLD, C(255, 233, 188), DT_SINGLELINE | DT_VCENTER | DT_CENTER);
        RoundBox(dc,653,417,859,481,C(86,66,48),C(229,190,128),12,2);
        RECT returnButton{ 659, 420, 853, 478 };
        Text(dc, L"타이틀로 돌아가기", returnButton, 16, FW_BOLD, C(255, 233, 188), DT_SINGLELINE | DT_VCENTER | DT_CENTER);
        RECT hint{ 398, 484, 883, 511 };
        Text(dc, saveFailed?L"저장하지 못했어요. 다시 눌러 저장을 시도하세요.":L"진행 상황은 계절별로 저장됩니다.",
            hint, 14, FW_NORMAL, saveFailed?C(255,190,151):C(190,200,171), DT_SINGLELINE | DT_VCENTER | DT_CENTER);
    }
}

void WorldMode::Begin(GameSeason season)
{
    houseInterior_.Reset();
    naruHut_.Close();
    haeonShop_.Close();
    dalsuHouse_.Close();
    season_ = season;
    autosaveSeconds_=0.0f;
    activeBuildingId_=0;
    hasCaughtFish_=false;
    lastFishZone_=WaterZone::None;
    sessionStarted_=false;
    returnToTitleRequested_=false;
    titleSaveFailed_=false;
    elapsedSeconds_ = 0.0f;
    fishingTimer_ = 0.0f;
    toastSeconds_ = 5.5f;
    toastText_ = L"물비늘 섬에 도착했어요. 강가 오두막 문으로 들어가 나루를 만나보세요.";
    playerX_ = kPlayerStartX;
    playerY_ = kPlayerStartY;
    cameraX_ = 0;
    cameraY_ = 0;
    bobberX_ = 0;
    bobberY_ = 0;
    fishProgress_ = 0.0f;
    lineTension_ = 0.0f;
    fightSurgeTimer_ = 0.0f;
    fightSurgeSeconds_ = 0.0f;
    fishingClickPulse_ = 0.0f;
    fishingReelHeld_ = false;
    fishCount_ = 0;
    fishSaleValue_ = 0;
    lastFishRarity_ = 0;
    lastFishZone_=WaterZone::None;
    hasCaughtFish_=false;
    rodUpgradeLevel_ = 0;
    for (int& count : fruitCounts_)
        count = 0;
    for (bool& harvested : fruitHarvested_)
        harvested = false;
    rareFishBonus_ = 0;
    rareBuffCatches_ = 0;
    fishRngState_ = static_cast<unsigned int>(GetTickCount()) ^ 0xA341316Cu;
    if (fishRngState_ == 0)
        fishRngState_ = 0x6D2B79F5u;
    lastFishName_ = L"아직 없음";
    gold_ = 0;
    objectiveStep_ = 0;
    shopPage_ = 0;
    selectedOffer_ = 0;
    for (int& count : decorOwned_)
        count = 0;
    guideTalked_ = false;
    firstFishSold_ = false;
    decorBought_ = false;
    paused_ = false;
    inventoryOpen_ = false;
    dialogueOpen_ = false;
    shopOpen_ = false;
    rodUpgradeOpen_ = false;
    insideHome_ = false;
    insideNpcBuilding_ = false;
    activeBuildingId_=0;
    mapOpen_ = false;
    pointerOnControl_ = false;
    dialogueAfterSale_ = false;
    fishingState_ = FishingState::Idle;
    fishingZone_ = WaterZone::None;
    dialogueNpc_ = Npc::None;
    ClearInput();
    UpdateCamera();
    sessionStarted_=true;
    if(LoadSeasonProgress())
    {
        toastText_=L"이 계절의 저장된 여정을 이어갑니다.";
        toastSeconds_=4.5f;
    }
}

bool WorldMode::SaveProgress() const
{
    if(!sessionStarted_)
        return false;
    SeasonSaveRecord record{};
    record.byteSize=static_cast<std::uint32_t>(sizeof(record));
    record.season=static_cast<int>(season_);
    record.elapsedSeconds=elapsedSeconds_;
    record.fishingTimer=fishingTimer_;
    record.fishProgress=fishProgress_;
    record.lineTension=lineTension_;
    record.fightSurgeTimer=fightSurgeTimer_;
    record.fightSurgeSeconds=fightSurgeSeconds_;
    record.fishingClickPulse=fishingClickPulse_;
    record.playerX=playerX_;
    record.playerY=playerY_;
    record.bobberX=bobberX_;
    record.bobberY=bobberY_;
    record.fishCount=fishCount_;
    record.fishSaleValue=fishSaleValue_;
    record.lastFishRarity=lastFishRarity_;
    record.rodUpgradeLevel=rodUpgradeLevel_;
    record.gold=gold_;
    record.objectiveStep=objectiveStep_;
    record.rareFishBonus=rareFishBonus_;
    record.rareBuffCatches=rareBuffCatches_;
    record.fishingState=static_cast<int>(fishingState_);
    record.fishingZone=static_cast<int>(fishingZone_);
    record.lastFishZone=static_cast<int>(lastFishZone_);
    record.activeBuildingId=insideNpcBuilding_?activeBuildingId_:0;
    record.fishRngState=fishRngState_;
    record.flags=(guideTalked_?1:0)|(firstFishSold_?2:0)|(decorBought_?4:0)|
        (insideHome_?8:0)|(dialogueAfterSale_?16:0)|(hasCaughtFish_?32:0);
    for(int i=0;i<12;++i) record.fruitCounts[i]=fruitCounts_[i];
    for(int i=0;i<kFruitPatchCount;++i) record.fruitHarvested[i]=fruitHarvested_[i]?1:0;
    for(int i=0;i<kHomeDecorItemCount;++i) record.decorOwned[i]=decorOwned_[i];
    record.houseState=houseInterior_.CaptureSnapshot();
    record.naruState=naruHut_.CaptureSnapshot();
    record.haeonState=haeonShop_.CaptureSnapshot();
    record.dalsuState=dalsuHouse_.CaptureSnapshot();
    return WriteSeasonSave(record,season_);
}

bool WorldMode::LoadSeasonProgress()
{
    SeasonSaveRecord record{};
    if(!ReadSeasonSave(record,season_))
        return false;
    const auto safeFloat=[](float value,float fallback,float minimum,float maximum)
    {
        return std::isfinite(value)?std::clamp(value,minimum,maximum):fallback;
    };
    elapsedSeconds_=safeFloat(record.elapsedSeconds,0.0f,0.0f,1.0e8f);
    fishingTimer_=safeFloat(record.fishingTimer,0.0f,0.0f,120.0f);
    fishProgress_=safeFloat(record.fishProgress,0.0f,0.0f,100.0f);
    lineTension_=safeFloat(record.lineTension,0.0f,0.0f,100.0f);
    fightSurgeTimer_=safeFloat(record.fightSurgeTimer,0.0f,0.0f,120.0f);
    fightSurgeSeconds_=safeFloat(record.fightSurgeSeconds,0.0f,0.0f,120.0f);
    fishingClickPulse_=safeFloat(record.fishingClickPulse,0.0f,0.0f,2.0f);
    playerX_=std::clamp(record.playerX,42,kWorldWidth-42);
    playerY_=std::clamp(record.playerY,48,kWorldHeight-45);
    bobberX_=std::clamp(record.bobberX,0,kWorldWidth);
    bobberY_=std::clamp(record.bobberY,0,kWorldHeight);
    fishCount_=std::clamp(record.fishCount,0,1000000);
    fishSaleValue_=std::clamp(record.fishSaleValue,0,100000000);
    lastFishRarity_=std::clamp(record.lastFishRarity,0,2);
    rodUpgradeLevel_=std::clamp(record.rodUpgradeLevel,0,kRodUpgradeCount);
    gold_=std::clamp(record.gold,0,100000000);
    objectiveStep_=std::clamp(record.objectiveStep,0,4);
    rareFishBonus_=std::clamp(record.rareFishBonus,0,95);
    rareBuffCatches_=std::clamp(record.rareBuffCatches,0,3);
    fishingState_=record.fishingState>=static_cast<int>(FishingState::Idle) &&
        record.fishingState<=static_cast<int>(FishingState::Caught)
        ?static_cast<FishingState>(record.fishingState):FishingState::Idle;
    fishingZone_=record.fishingZone>=static_cast<int>(WaterZone::None) &&
        record.fishingZone<=static_cast<int>(WaterZone::Sea)
        ?static_cast<WaterZone>(record.fishingZone):WaterZone::None;
    lastFishZone_=record.lastFishZone>=static_cast<int>(WaterZone::None) &&
        record.lastFishZone<=static_cast<int>(WaterZone::Sea)
        ?static_cast<WaterZone>(record.lastFishZone):WaterZone::None;
    fishRngState_=record.fishRngState?record.fishRngState:0x6D2B79F5u;
    guideTalked_=(record.flags&1)!=0;
    firstFishSold_=(record.flags&2)!=0;
    decorBought_=(record.flags&4)!=0;
    dialogueAfterSale_=(record.flags&16)!=0;
    hasCaughtFish_=(record.flags&32)!=0;
    for(int i=0;i<12;++i) fruitCounts_[i]=std::clamp(record.fruitCounts[i],0,1000000);
    for(int i=0;i<kFruitPatchCount;++i) fruitHarvested_[i]=record.fruitHarvested[i]!=0;
    for(int i=0;i<kHomeDecorItemCount;++i) decorOwned_[i]=std::clamp(record.decorOwned[i],0,1000000);

    houseInterior_.RestoreSnapshot(record.houseState);
    insideHome_=(record.flags&8)!=0 && houseInterior_.IsOpen();
    const int savedBuilding=record.activeBuildingId>=1 && record.activeBuildingId<=3?record.activeBuildingId:0;
    NpcInteriorMode::Snapshot naruState=record.naruState;
    NpcInteriorMode::Snapshot haeonState=record.haeonState;
    NpcInteriorMode::Snapshot dalsuState=record.dalsuState;
    naruState.open=savedBuilding==1;
    haeonState.open=savedBuilding==2;
    dalsuState.open=savedBuilding==3;
    naruHut_.RestoreSnapshot(naruState);
    haeonShop_.RestoreSnapshot(haeonState);
    dalsuHouse_.RestoreSnapshot(dalsuState);
    activeBuildingId_=insideHome_?0:savedBuilding;
    insideNpcBuilding_=!insideHome_ && activeBuildingId_!=0;

    paused_=false;
    inventoryOpen_=false;
    dialogueOpen_=false;
    dialogueNpc_=Npc::None;
    shopOpen_=false;
    rodUpgradeOpen_=false;
    mapOpen_=false;
    pointerOnControl_=false;
    fishingReelHeld_=false;
    ClearInput();
    lastFishName_=hasCaughtFish_ && lastFishZone_!=WaterZone::None
        ?FishForRarity(season_,lastFishZone_,lastFishRarity_):L"아직 없음";
    UpdateCamera();
    return true;
}

bool WorldMode::ConsumeReturnToTitleRequest()
{
    const bool requested=returnToTitleRequested_;
    returnToTitleRequested_=false;
    return requested;
}

void WorldMode::Update(float deltaSeconds)
{
    if(sessionStarted_)
    {
        autosaveSeconds_+=deltaSeconds;
        if(autosaveSeconds_>=8.0f)
        {
            SaveProgress();
            autosaveSeconds_=0.0f;
        }
    }
    if (insideNpcBuilding_)
    {
        elapsedSeconds_ += deltaSeconds;
        if (toastSeconds_ > 0.0f)
            toastSeconds_ = std::max(0.0f, toastSeconds_ - deltaSeconds);
        if (!paused_ && !inventoryOpen_ && !dialogueOpen_ && !shopOpen_ && !rodUpgradeOpen_)
        {
            if (NpcInteriorMode* interior=ActiveNpcInterior())
                interior->Update(deltaSeconds);
        }
        return;
    }
    if (insideHome_)
    {
        if(!paused_)
            houseInterior_.Update(deltaSeconds);
        return;
    }
    elapsedSeconds_ += deltaSeconds;
    if (toastSeconds_ > 0.0f)
        toastSeconds_ = std::max(0.0f, toastSeconds_ - deltaSeconds);
    if (fishingClickPulse_ > 0.0f)
        fishingClickPulse_ = std::max(0.0f, fishingClickPulse_ - deltaSeconds);

    if (paused_ || inventoryOpen_ || dialogueOpen_ || shopOpen_ || rodUpgradeOpen_ || mapOpen_)
        return;

    if (fishingState_ == FishingState::Waiting)
    {
        fishingTimer_ -= deltaSeconds;
        if (fishingTimer_ <= 0.0f)
        {
            fishingState_ = FishingState::Bite;
            fishingTimer_ = 1.9f;
            fishingClickPulse_ = 0.0f;
        }
        return;
    }
    if (fishingState_ == FishingState::Bite)
    {
        fishingTimer_ -= deltaSeconds;
        if (fishingTimer_ <= 0.0f)
            LeaveFishing(L"입질을 놓쳤어요. 다음에는 Space나 마우스 클릭으로 재빨리 낚아채세요.");
        return;
    }
    if (fishingState_ == FishingState::Fighting)
    {
        if (fightSurgeSeconds_ > 0.0f)
            fightSurgeSeconds_ = std::max(0.0f, fightSurgeSeconds_ - deltaSeconds);
        fightSurgeTimer_ -= deltaSeconds;
        if (fightSurgeTimer_ <= 0.0f && fightSurgeSeconds_ <= 0.0f)
        {
            fightSurgeSeconds_ = 0.72f;
            fightSurgeTimer_ = 1.8f + static_cast<float>((static_cast<int>(elapsedSeconds_ * 7.0f) % 5)) * 0.27f;
        }

        const bool fishSurging = fightSurgeSeconds_ > 0.0f;
        if (fishingReelHeld_)
        {
            fishProgress_ += (fishSurging ? 8.0f : 19.0f) * deltaSeconds;
            lineTension_ += (fishSurging ? 39.0f : 17.0f) * deltaSeconds;
        }
        else
        {
            lineTension_ -= (fishSurging ? 7.0f : 31.0f) * deltaSeconds;
            if (fishSurging)
                fishProgress_ -= 1.5f * deltaSeconds;
        }
        fishProgress_ = std::clamp(fishProgress_, 0.0f, 100.0f);
        lineTension_ = std::clamp(lineTension_, 0.0f, 100.0f);
        if (lineTension_ >= 100.0f)
            LeaveFishing(L"낚싯줄이 끊어졌어요. 물고기가 버틸 때 Space를 놓아 장력을 낮춰보세요.");
        else if (fishProgress_ >= 100.0f)
            LandFish();
        return;
    }
    if (fishingState_ == FishingState::Caught)
    {
        fishingTimer_ -= deltaSeconds;
        if (fishingTimer_ <= 0.0f)
            LeaveFishing(L"낚시 성공! TAB 키로 가방에서 잡은 물고기를 확인하세요.");
        return;
    }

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

int WorldMode::BuildingAt(int x, int y) const
{
    if (Inside(x,y,kNaruHutX-118,kNaruHutY-125,kNaruHutX+118,kNaruHutY+22)) return 1;
    if (Inside(x,y,kMarketX-112,kMarketY-139,kMarketX+112,kMarketY+16)) return 2;
    if (Inside(x,y,kDalsuHouseX-132,kDalsuHouseY-193,kDalsuHouseX+132,kDalsuHouseY+28)) return 3;
    return 0;
}

bool WorldMode::IsNearBuildingEntrance(int building) const
{
    int doorX=0,doorY=0;
    if(building==1) { doorX=kNaruHutX+40; doorY=kNaruHutY+34; }
    else if(building==2) { doorX=kMarketX+5; doorY=kMarketY+43; }
    else if(building==3) { doorX=kDalsuHouseX+38; doorY=kDalsuHouseY+42; }
    else return false;
    const int dx=playerX_-doorX,dy=playerY_-doorY;
    return dx*dx+dy*dy<=190*190;
}

NpcInteriorMode* WorldMode::ActiveNpcInterior()
{
    if(naruHut_.IsOpen()) return &naruHut_;
    if(haeonShop_.IsOpen()) return &haeonShop_;
    if(dalsuHouse_.IsOpen()) return &dalsuHouse_;
    return nullptr;
}

const NpcInteriorMode* WorldMode::ActiveNpcInterior() const
{
    if(naruHut_.IsOpen()) return &naruHut_;
    if(haeonShop_.IsOpen()) return &haeonShop_;
    if(dalsuHouse_.IsOpen()) return &dalsuHouse_;
    return nullptr;
}

int WorldMode::FruitPatchAt(int x, int y) const
{
    for (int i = 0; i < kFruitPatchCount; ++i)
    {
        const FruitPatch& patch = kFruitPatches[i];
        if (x >= patch.x - 45 && x <= patch.x + 45 && y >= patch.y - 39 && y <= patch.y + 21)
            return i;
    }
    return -1;
}

int WorldMode::RollFishRarity()
{
    fishRngState_ ^= fishRngState_ << 13;
    fishRngState_ ^= fishRngState_ >> 17;
    fishRngState_ ^= fishRngState_ << 5;
    const int roll = static_cast<int>(fishRngState_ % 100u);
    const int rareChance = 5 + RodRareBonus(rodUpgradeLevel_) + rareFishBonus_;
    if (roll < rareChance)
        return 2;
    if (roll < rareChance + 25)
        return 1;
    return 0;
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

void WorldMode::HandlePauseClick(int canvasX,int canvasY)
{
    if(Inside(canvasX,canvasY,421,417,627,481))
    {
        paused_=false;
        titleSaveFailed_=false;
    }
    else if(Inside(canvasX,canvasY,653,417,859,481))
    {
        if(SaveProgress())
        {
            titleSaveFailed_=false;
            paused_=false;
            returnToTitleRequested_=true;
        }
        else
            titleSaveFailed_=true;
    }
}

void WorldMode::OpenDialogue(Npc npc)
{
    dialogueNpc_ = npc;
    dialogueOpen_ = true;
    shopOpen_ = false;
    rodUpgradeOpen_ = false;
    dialogueAfterSale_ = false;
}

void WorldMode::TwitchFishingLine()
{
    if (fishingState_ != FishingState::Waiting || fishingClickPulse_ > 0.0f)
        return;
    fishingTimer_ = std::max(0.65f, fishingTimer_ - 0.32f);
    fishingClickPulse_ = 0.48f;
}

void WorldMode::HookFish()
{
    if (fishingState_ != FishingState::Bite)
        return;
    fishingState_ = FishingState::Fighting;
    fishingTimer_ = 0.0f;
    fishProgress_ = 0.0f;
    lineTension_ = 30.0f;
    fightSurgeTimer_ = 1.25f;
    fightSurgeSeconds_ = 0.0f;
    fishingClickPulse_ = 0.0f;
    fishingReelHeld_ = false;
}

void WorldMode::PumpFish()
{
    if (fishingState_ != FishingState::Fighting)
        return;

    if (lineTension_ < 28.0f)
    {
        fishProgress_ += 4.0f;
        lineTension_ += 9.0f;
    }
    else if (lineTension_ <= 70.0f)
    {
        fishProgress_ += 12.0f;
        lineTension_ += 13.0f;
    }
    else if (lineTension_ <= 84.0f)
    {
        fishProgress_ += 4.0f;
        lineTension_ += 19.0f;
    }
    else
    {
        fishProgress_ += 1.0f;
        lineTension_ += 25.0f;
    }
    fishingClickPulse_ = 0.42f;

    if (lineTension_ >= 100.0f)
        LeaveFishing(L"낚싯줄이 끊어졌어요. 물고기가 버틸 때 Space를 놓아 장력을 낮춰보세요.");
    else if (fishProgress_ >= 100.0f)
        LandFish();
}

void WorldMode::LandFish()
{
    if (fishingState_ != FishingState::Fighting)
        return;
    lastFishRarity_ = RollFishRarity();
    lastFishName_ = FishForRarity(season_, fishingZone_, lastFishRarity_);
    lastFishZone_=fishingZone_;
    hasCaughtFish_=true;
    ++fishCount_;
    fishSaleValue_ += FishSaleValue(lastFishRarity_);
    if (rareBuffCatches_ > 0)
    {
        --rareBuffCatches_;
        if (rareBuffCatches_ == 0)
            rareFishBonus_ = 0;
    }
    objectiveStep_ = std::max(objectiveStep_, 2);
    fishingState_ = FishingState::Caught;
    fishingTimer_ = 3.6f;
    fishProgress_ = 100.0f;
    lineTension_ = 0.0f;
    fishingReelHeld_ = false;
    ClearInput();
}

void WorldMode::LeaveFishing(const wchar_t* message)
{
    fishingState_ = FishingState::Idle;
    fishingZone_ = WaterZone::None;
    fishingTimer_ = 0.0f;
    fishProgress_ = 0.0f;
    lineTension_ = 0.0f;
    fightSurgeTimer_ = 0.0f;
    fightSurgeSeconds_ = 0.0f;
    fishingClickPulse_ = 0.0f;
    ClearInput();
    if (message)
        Notify(message, 4.0f);
}

void WorldMode::HandleMouseMove(int clientX, int clientY, int clientWidth, int clientHeight)
{
    if (insideHome_)
    {
        if(paused_)
        {
            int x=0,y=0;
            pointerOnControl_=ToCanvas(clientX,clientY,clientWidth,clientHeight,x,y) &&
                (Inside(x,y,421,417,627,481)||Inside(x,y,653,417,859,481));
            return;
        }
        houseInterior_.HandleMouseMove(clientX,clientY,clientWidth,clientHeight);
        pointerOnControl_=houseInterior_.IsPointerOnControl();
        return;
    }
    if (insideNpcBuilding_ && !paused_ && !inventoryOpen_ && !dialogueOpen_ &&
        !shopOpen_ && !rodUpgradeOpen_ && !mapOpen_)
    {
        if (NpcInteriorMode* interior=ActiveNpcInterior())
            pointerOnControl_=interior->HandleMouseMove(clientX,clientY,clientWidth,clientHeight);
        else
            pointerOnControl_=false;
        return;
    }
    int x = 0;
    int y = 0;
    if (!ToCanvas(clientX, clientY, clientWidth, clientHeight, x, y))
    {
        pointerOnControl_ = false;
        return;
    }
    if (paused_)
        pointerOnControl_ = Inside(x,y,421,417,627,481) || Inside(x,y,653,417,859,481);
    else if (inventoryOpen_)
        pointerOnControl_ = Inside(x, y, 518, 477, 766, 526) ||
            InsideRect(x,y,FruitInventorySlotBounds(0)) ||
            InsideRect(x,y,FruitInventorySlotBounds(1)) ||
            InsideRect(x,y,FruitInventorySlotBounds(2));
    else if (fishingState_ != FishingState::Idle)
        pointerOnControl_ = true;
    else if (mapOpen_)
        pointerOnControl_ = InsideRect(x,y,WorldMapPanel());
    else if (rodUpgradeOpen_)
        pointerOnControl_ = InsideRect(x,y,RodUpgradePanelBounds());
    else if (shopOpen_)
    {
        pointerOnControl_ = OfferAt(x, y, shopPage_) >= 0 ||
            InsideRect(x, y, ShopBuyBounds()) || InsideRect(x, y, ShopSellBounds()) ||
            InsideRect(x, y, ShopCloseBounds()) || InsideRect(x, y, ShopPreviousBounds()) ||
            InsideRect(x, y, ShopNextBounds());
    }
    else if (dialogueOpen_)
        pointerOnControl_ = Inside(x, y, 771, 624, 1207, 672);
    else if (InsideRect(x,y,MiniMapBounds()))
        pointerOnControl_ = true;
    else
        pointerOnControl_ = insideNpcBuilding_ || BuildingAt(x + cameraX_, y + cameraY_) != 0;
}

void WorldMode::HandleMouseClick(int clientX, int clientY, int clientWidth, int clientHeight)
{
    if(insideHome_ && paused_)
    {
        int x=0,y=0;
        if(ToCanvas(clientX,clientY,clientWidth,clientHeight,x,y))
            HandlePauseClick(x,y);
        return;
    }
    if (insideHome_)
    {
        houseInterior_.HandleMouseClick(clientX,clientY,clientWidth,clientHeight,decorOwned_);
        insideHome_=houseInterior_.IsOpen();
        pointerOnControl_=false;
        return;
    }
    int x = 0;
    int y = 0;
    if (!ToCanvas(clientX, clientY, clientWidth, clientHeight, x, y))
        return;

    if (insideNpcBuilding_ && !paused_ && !inventoryOpen_ && !dialogueOpen_ &&
        !shopOpen_ && !rodUpgradeOpen_ && !mapOpen_)
    {
        NpcInteriorMode* interior=ActiveNpcInterior();
        if(!interior) return;
        const NpcInteriorMode::ClickResult result=interior->HandleMouseClick(clientX,clientY,clientWidth,clientHeight);
        if(result==NpcInteriorMode::ClickResult::Exit)
        {
            interior->Close();
            insideNpcBuilding_=false;
            activeBuildingId_=0;
            pointerOnControl_=false;
            ClearInput();
            return;
        }
        if(result==NpcInteriorMode::ClickResult::TooFar)
        {
            Notify(L"NPC에게 더 가까이 다가가야 대화할 수 있어요.");
            return;
        }
        if(result==NpcInteriorMode::ClickResult::Talk)
        {
            OpenDialogue(static_cast<Npc>(interior->ResidentId()));
            interior->ClearMovement();
            return;
        }
        return;
    }

    if (mapOpen_)
    {
        if (InsideRect(x,y,WorldMapClose()) || !InsideRect(x,y,WorldMapPanel()))
            mapOpen_ = false;
        return;
    }
    if (rodUpgradeOpen_)
    {
        if (InsideRect(x,y,RodUpgradeCloseBounds()) || !InsideRect(x,y,RodUpgradePanelBounds()))
        {
            rodUpgradeOpen_ = false;
            return;
        }
        if (rodUpgradeLevel_ < kRodUpgradeCount &&
            InsideRect(x,y,RodUpgradeButtonBounds(rodUpgradeLevel_)))
        {
            const RodUpgradeInfo& upgrade = kRodUpgrades[rodUpgradeLevel_];
            if (gold_ < upgrade.price)
            {
                Notify(L"골드가 부족해요. 물고기를 팔아 골드를 모아보세요.");
                return;
            }
            gold_ -= upgrade.price;
            ++rodUpgradeLevel_;
            return;
        }
        return;
    }
    if (fishingState_ == FishingState::Idle && !paused_ && !inventoryOpen_ && !dialogueOpen_ && !shopOpen_ &&
        InsideRect(x,y,MiniMapBounds()))
    {
        mapOpen_ = true;
        return;
    }

    if (shopOpen_)
    {
        if (InsideRect(x, y, ShopCloseBounds()))
        {
            shopOpen_ = false;
            return;
        }
        if (InsideRect(x, y, ShopPreviousBounds()))
        {
            shopPage_ = (shopPage_ + kShopPageCount - 1) % kShopPageCount;
            selectedOffer_ = shopPage_ * kOffersPerPage;
            return;
        }
        if (InsideRect(x, y, ShopNextBounds()))
        {
            shopPage_ = (shopPage_ + 1) % kShopPageCount;
            selectedOffer_ = shopPage_ * kOffersPerPage;
            return;
        }
        if (InsideRect(x, y, ShopSellBounds()))
        {
            if (fishCount_ > 0)
            {
                gold_ += fishSaleValue_;
                fishCount_ = 0;
                fishSaleValue_ = 0;
                firstFishSold_ = true;
                objectiveStep_ = std::max(objectiveStep_, 3);
                Notify(L"물고기를 판매했어요. 골드로 원하는 가구를 골라보세요.");
            }
            return;
        }
        const int offerIndex = OfferAt(x, y, shopPage_);
        if (offerIndex >= 0)
        {
            selectedOffer_ = offerIndex;
            return;
        }
        if (InsideRect(x, y, ShopBuyBounds()))
        {
            const HomeDecorItem& offer = kDecorOffers[std::clamp(selectedOffer_, 0, kDecorOfferCount - 1)];
            if (gold_ < offer.price)
            {
                Notify(L"골드가 부족해요. 물고기를 낚아 시장에서 판매해보세요.");
                return;
            }
            gold_ -= offer.price;
            ++decorOwned_[selectedOffer_];
            decorBought_ = true;
            if (firstFishSold_)
                objectiveStep_ = std::max(objectiveStep_, 4);
            Notify(L"구매했어요! 선택한 가구가 집 보관함에 추가됐어요.");
            return;
        }
        return;
    }

    if (paused_)
    {
        HandlePauseClick(x,y);
        return;
    }
    if (inventoryOpen_)
    {
        for (int slot = 0; slot < 3; ++slot)
        {
            if (!InsideRect(x,y,FruitInventorySlotBounds(slot)))
                continue;
            const int fruitIndex = FruitIndexForSeason(season_,slot);
            if (fruitCounts_[fruitIndex] <= 0)
                return;
            const FruitInfo& fruit = kFruitCatalog[fruitIndex];
            --fruitCounts_[fruitIndex];
            rareFishBonus_ = fruit.rareFishBonus;
            rareBuffCatches_ = 3;
            if (fruit.rarity == FruitRarity::Rare)
                Notify(L"희귀 열매를 먹었어요. 다음 3회의 낚시에서 희귀 물고기 확률이 14% 올라가요.");
            else if (fruit.rarity == FruitRarity::Uncommon)
                Notify(L"고급 열매를 먹었어요. 다음 3회의 낚시에서 희귀 물고기 확률이 8% 올라가요.");
            else
                Notify(L"열매를 먹었어요. 다음 3회의 낚시에서 희귀 물고기 확률이 4% 올라가요.");
            return;
        }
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
                Notify(L"좋아요. 이제 강이나 바다를 클릭해 찌를 던져보세요.");
                return;
            }
            if (dialogueNpc_ == Npc::Haeon)
            {
                shopOpen_ = true;
                shopPage_ = 0;
                selectedOffer_ = 0;
                dialogueOpen_ = false;
                dialogueNpc_ = Npc::None;
                return;
            }
            if (dialogueNpc_ == Npc::Dalsu)
            {
                rodUpgradeOpen_ = true;
                dialogueOpen_ = false;
                dialogueNpc_ = Npc::None;
                return;
            }
            dialogueOpen_ = false;
            dialogueNpc_ = Npc::None;
            return;
        }
        return;
    }

    if (fishingState_ != FishingState::Idle)
    {
        if (fishingState_ == FishingState::Waiting)
            TwitchFishingLine();
        else if (fishingState_ == FishingState::Bite)
            HookFish();
        else if (fishingState_ == FishingState::Fighting)
            PumpFish();
        else if (fishingState_ == FishingState::Caught)
            LeaveFishing(L"낚시 성공! TAB 키로 가방에서 잡은 물고기를 확인하세요.");
        return;
    }

    const int worldX = x + cameraX_;
    const int worldY = y + cameraY_;
    if (Inside(worldX,worldY,kHomeX-125,kHomeY-210,kHomeX+140,kHomeY+40))
    {
        const int dx=playerX_-(kHomeX+34);
        const int dy=playerY_-(kHomeY-52);
        if(dx*dx+dy*dy>225*225)
        {
            Notify(L"집 문 가까이 다가가서 다시 클릭하세요.");
            return;
        }
        insideHome_=true;
        houseInterior_.Enter();
        ClearInput();
        return;
    }
    const int building=BuildingAt(worldX,worldY);
    if(building!=0)
    {
        if(!IsNearBuildingEntrance(building))
        {
            const wchar_t* buildingName=building==1?L"나루의 낚시 오두막":(building==2?L"해온의 어물전":L"달수의 집");
            wchar_t message[96]{};
            wsprintfW(message,L"%s 문 앞으로 다가가서 입장하세요.",buildingName);
            Notify(message);
            return;
        }
        if(building==1) naruHut_.Enter();
        else if(building==2) haeonShop_.Enter();
        else dalsuHouse_.Enter();
        insideNpcBuilding_=true;
        activeBuildingId_=building;
        dialogueOpen_=false;
        shopOpen_=false;
        rodUpgradeOpen_=false;
        inventoryOpen_=false;
        paused_=false;
        mapOpen_=false;
        pointerOnControl_=false;
        ClearInput();
        return;
    }
    const int fruitPatchIndex = FruitPatchAt(worldX,worldY);
    if (fruitPatchIndex >= 0)
    {
        const FruitPatch& patch = kFruitPatches[fruitPatchIndex];
        const int dx = playerX_ - patch.x;
        const int dy = playerY_ - patch.y;
        if (dx*dx + dy*dy > 175*175)
        {
            Notify(L"열매 덤불 가까이 다가가서 클릭해 수확하세요.");
            return;
        }
        if (fruitHarvested_[fruitPatchIndex])
        {
            Notify(L"이 덤불의 열매는 이미 모두 수확했어요.");
            return;
        }
        const int fruitIndex = FruitIndexForSeason(season_,patch.fruitProfile);
        fruitCounts_[fruitIndex] += patch.yield;
        fruitHarvested_[fruitPatchIndex] = true;
        Notify(L"계절 열매를 수확했어요. TAB 키로 가방에서 열매와 낚시 효과를 확인하세요.");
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
        if (fishingState_ == FishingState::Idle)
        {
            bobberX_ = worldX;
            bobberY_ = worldY;
            fishingZone_ = zone;
            fishingState_ = FishingState::Waiting;
            fishingTimer_ = 2.0f + static_cast<float>((static_cast<int>(elapsedSeconds_ * 3.0f) % 5)) * 0.35f;
            fishProgress_ = 0.0f;
            lineTension_ = 0.0f;
            fightSurgeTimer_ = 0.0f;
            fightSurgeSeconds_ = 0.0f;
            fishingClickPulse_ = 0.0f;
            ClearInput();
            Notify(L"찌를 던졌어요. 물결을 살펴보며 입질을 기다리세요.");
        }
        return;
    }
}

void WorldMode::HandleKeyDown(WPARAM key, bool isRepeat)
{
    if (insideNpcBuilding_)
    {
        const bool overlayOpen=paused_||inventoryOpen_||dialogueOpen_||shopOpen_||rodUpgradeOpen_||mapOpen_;
        if(key=='W'||key=='A'||key=='S'||key=='D'||key==VK_UP||key==VK_LEFT||key==VK_DOWN||key==VK_RIGHT)
        {
            if(!overlayOpen)
                if(NpcInteriorMode* interior=ActiveNpcInterior()) interior->HandleKeyDown(key,isRepeat);
            return;
        }
        if(key==VK_ESCAPE&&!isRepeat)
        {
            if(shopOpen_) shopOpen_=false;
            else if(rodUpgradeOpen_) rodUpgradeOpen_=false;
            else if(inventoryOpen_) inventoryOpen_=false;
            else if(dialogueOpen_) { dialogueOpen_=false; dialogueNpc_=Npc::None; }
            else if(paused_) paused_=false;
            else
            {
                if(NpcInteriorMode* interior=ActiveNpcInterior()) interior->Close();
                insideNpcBuilding_=false;
                activeBuildingId_=0;
                pointerOnControl_=false;
            }
            ClearInput();
            return;
        }
        if(isRepeat) return;
        if(key==VK_TAB)
        {
            inventoryOpen_=!inventoryOpen_;
            if(inventoryOpen_)
            {
                paused_=false;
                dialogueOpen_=false;
                dialogueNpc_=Npc::None;
                shopOpen_=false;
                rodUpgradeOpen_=false;
            }
            ClearInput();
            return;
        }
        if(key=='E')
        {
            paused_=!paused_;
            if(paused_)
            {
                inventoryOpen_=false;
                dialogueOpen_=false;
                dialogueNpc_=Npc::None;
                shopOpen_=false;
                rodUpgradeOpen_=false;
            }
            ClearInput();
            return;
        }
        return;
    }
    if (insideHome_)
    {
        if(!isRepeat && key==VK_ESCAPE)
        {
            if(paused_)
            {
                paused_=false;
                titleSaveFailed_=false;
            }
            else
            {
                houseInterior_.Close();
                insideHome_=false;
            }
        }
        else if(!isRepeat && key=='E')
        {
            paused_=!paused_;
            if(paused_)
            {
                inventoryOpen_=false;
                dialogueOpen_=false;
                shopOpen_=false;
                rodUpgradeOpen_=false;
                mapOpen_=false;
            }
            titleSaveFailed_=false;
            ClearInput();
        }
        return;
    }
    if (key == 'W' || key == VK_UP) { if (fishingState_ == FishingState::Idle) keys_[0] = true; return; }
    if (key == 'A' || key == VK_LEFT) { if (fishingState_ == FishingState::Idle) keys_[1] = true; return; }
    if (key == 'S' || key == VK_DOWN) { if (fishingState_ == FishingState::Idle) keys_[2] = true; return; }
    if (key == 'D' || key == VK_RIGHT) { if (fishingState_ == FishingState::Idle) keys_[3] = true; return; }
    if (key == VK_SPACE)
    {
        if (paused_ || inventoryOpen_)
            return;
        if (fishingState_ == FishingState::Fighting)
            fishingReelHeld_ = true;
        else if (!isRepeat && fishingState_ == FishingState::Waiting)
            TwitchFishingLine();
        else if (!isRepeat && fishingState_ == FishingState::Bite)
            HookFish();
        else if (!isRepeat && fishingState_ == FishingState::Caught)
            LeaveFishing(L"낚시 성공! TAB 키로 가방에서 잡은 물고기를 확인하세요.");
        return;
    }
    if (isRepeat)
        return;
    if (key == VK_ESCAPE && mapOpen_)
    {
        mapOpen_ = false;
        return;
    }
    if (key == VK_ESCAPE && rodUpgradeOpen_)
    {
        rodUpgradeOpen_ = false;
        return;
    }
    if (key == VK_ESCAPE && fishingState_ != FishingState::Idle)
    {
        LeaveFishing(fishingState_ == FishingState::Caught
            ? L"낚시 성공! TAB 키로 가방에서 잡은 물고기를 확인하세요."
            : L"낚시를 접고 물가로 돌아왔어요.");
        return;
    }
    if (key == VK_TAB)
    {
        inventoryOpen_ = !inventoryOpen_;
        if (inventoryOpen_)
        {
            paused_ = false;
            dialogueOpen_ = false;
            shopOpen_ = false;
            rodUpgradeOpen_ = false;
            mapOpen_ = false;
        }
    }
    else if (key == 'E')
    {
        if (mapOpen_)
        {
            mapOpen_ = false;
            return;
        }
        paused_ = !paused_;
        if (paused_)
        {
            inventoryOpen_ = false;
            dialogueOpen_ = false;
            shopOpen_ = false;
            rodUpgradeOpen_ = false;
            mapOpen_ = false;
        }
    }
}

void WorldMode::HandleKeyUp(WPARAM key)
{
    if (key == VK_SPACE)
    {
        fishingReelHeld_ = false;
        return;
    }
    if (insideNpcBuilding_)
    {
        if(NpcInteriorMode* interior=ActiveNpcInterior()) interior->HandleKeyUp(key);
        return;
    }
    if (key == 'W' || key == VK_UP) keys_[0] = false;
    if (key == 'A' || key == VK_LEFT) keys_[1] = false;
    if (key == 'S' || key == VK_DOWN) keys_[2] = false;
    if (key == 'D' || key == VK_RIGHT) keys_[3] = false;
}

void WorldMode::ClearInput()
{
    for (bool& key : keys_)
        key = false;
    fishingReelHeld_ = false;
    if(NpcInteriorMode* interior=ActiveNpcInterior())
        interior->ClearMovement();
}

void WorldMode::Draw(HDC target, int clientWidth, int clientHeight) const
{
    if (clientWidth <= 0 || clientHeight <= 0)
        return;
    if (insideHome_)
    {
        if(!paused_)
        {
            houseInterior_.Draw(target,clientWidth,clientHeight,decorOwned_,gold_);
            return;
        }
        HDC buffer=CreateCompatibleDC(target);
        HBITMAP bitmap=CreateCompatibleBitmap(target,clientWidth,clientHeight);
        HGDIOBJ oldBitmap=SelectObject(buffer,bitmap);
        Fill(buffer,0,0,clientWidth,clientHeight,C(13,29,36));
        houseInterior_.Draw(buffer,clientWidth,clientHeight,decorOwned_,gold_);
        const float pauseScale=std::min(clientWidth/static_cast<float>(kCanvasWidth),
            clientHeight/static_cast<float>(kCanvasHeight));
        const int pauseWidth=static_cast<int>(kCanvasWidth*pauseScale);
        const int pauseHeight=static_cast<int>(kCanvasHeight*pauseScale);
        SetMapMode(buffer,MM_ANISOTROPIC);
        SetWindowExtEx(buffer,kCanvasWidth,kCanvasHeight,nullptr);
        SetViewportExtEx(buffer,pauseWidth,pauseHeight,nullptr);
        SetViewportOrgEx(buffer,(clientWidth-pauseWidth)/2,(clientHeight-pauseHeight)/2,nullptr);
        DrawPause(buffer,titleSaveFailed_);
        SetMapMode(buffer,MM_TEXT);
        SetViewportOrgEx(buffer,0,0,nullptr);
        BitBlt(target,0,0,clientWidth,clientHeight,buffer,0,0,SRCCOPY);
        SelectObject(buffer,oldBitmap);
        DeleteObject(bitmap);
        DeleteDC(buffer);
        return;
    }
    if (insideNpcBuilding_)
    {
        HDC buffer=CreateCompatibleDC(target);
        HBITMAP bitmap=CreateCompatibleBitmap(target,clientWidth,clientHeight);
        HGDIOBJ oldBitmap=SelectObject(buffer,bitmap);
        Fill(buffer,0,0,clientWidth,clientHeight,C(13,29,36));
        const float roomScale=std::min(clientWidth/static_cast<float>(kCanvasWidth),
            clientHeight/static_cast<float>(kCanvasHeight));
        const int roomWidth=static_cast<int>(kCanvasWidth*roomScale);
        const int roomHeight=static_cast<int>(kCanvasHeight*roomScale);
        const int roomOffsetX=(clientWidth-roomWidth)/2;
        const int roomOffsetY=(clientHeight-roomHeight)/2;
        if(const NpcInteriorMode* interior=ActiveNpcInterior())
            interior->Draw(buffer,clientWidth,clientHeight);
        SetMapMode(buffer,MM_ANISOTROPIC);
        SetWindowExtEx(buffer,kCanvasWidth,kCanvasHeight,nullptr);
        SetViewportExtEx(buffer,roomWidth,roomHeight,nullptr);
        SetViewportOrgEx(buffer,roomOffsetX,roomOffsetY,nullptr);
        if(dialogueOpen_)
            DrawDialogue(buffer,dialogueNpc_,guideTalked_,fishCount_,firstFishSold_,decorBought_,gold_);
        else if(shopOpen_)
            DrawShop(buffer,gold_,fishCount_,fishSaleValue_,shopPage_,selectedOffer_,decorOwned_);
        else if(rodUpgradeOpen_)
            DrawRodUpgrade(buffer,gold_,rodUpgradeLevel_,rareFishBonus_,rareBuffCatches_);
        else if(inventoryOpen_)
            DrawInventory(buffer,lastFishName_,fishCount_,gold_,season_,fruitCounts_,
                rodUpgradeLevel_,rareFishBonus_,rareBuffCatches_,lastFishRarity_);
        else if(paused_)
            DrawPause(buffer,titleSaveFailed_);
        else if(toastSeconds_>0.0f)
        {
            RoundBox(buffer,380,112,902,157,C(37,55,51),C(191,164,112),12,1);
            RECT toast{390,115,892,154};
            Text(buffer,toastText_,toast,16,FW_BOLD,C(248,229,185),DT_SINGLELINE|DT_VCENTER|DT_CENTER);
        }
        SetMapMode(buffer,MM_TEXT);
        SetViewportOrgEx(buffer,0,0,nullptr);
        BitBlt(target,0,0,clientWidth,clientHeight,buffer,0,0,SRCCOPY);
        SelectObject(buffer,oldBitmap);
        DeleteObject(bitmap);
        DeleteDC(buffer);
        return;
    }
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
    if (fishingState_ != FishingState::Idle)
    {
        DrawFishingScene(buffer,season_,fishingZone_,elapsedSeconds_,fishingState_,fishingTimer_,
            fishProgress_,lineTension_,fishingReelHeld_,fightSurgeSeconds_,fishingClickPulse_,lastFishName_,lastFishRarity_);
        if (inventoryOpen_)
            DrawInventory(buffer,lastFishName_,fishCount_,gold_,season_,fruitCounts_,
                rodUpgradeLevel_,rareFishBonus_,rareBuffCatches_,lastFishRarity_);
        if (paused_)
            DrawPause(buffer,titleSaveFailed_);
    }
    else
    {
        // Render the world at canvas resolution so small signs and nameplates keep full glyph detail.
        HDC worldBuffer = CreateCompatibleDC(target);
        HBITMAP worldBitmap = CreateCompatibleBitmap(target, kCanvasWidth, kCanvasHeight);
        HGDIOBJ oldWorldBitmap = SelectObject(worldBuffer, worldBitmap);
        SetMapMode(worldBuffer, MM_ANISOTROPIC);
        SetWindowExtEx(worldBuffer, kCanvasWidth, kCanvasHeight, nullptr);
        SetViewportExtEx(worldBuffer, kCanvasWidth, kCanvasHeight, nullptr);
        SetViewportOrgEx(worldBuffer, -cameraX_, -cameraY_, nullptr);
        DrawOpenWorldMap(worldBuffer, season_, elapsedSeconds_, playerX_, playerY_,
            fishCount_, objectiveStep_, decorBought_, cameraX_, cameraY_, fruitHarvested_);
        // Restore the source bitmap to pixel coordinates before StretchBlt reads it.
        SetMapMode(worldBuffer, MM_TEXT);
        SetWindowOrgEx(worldBuffer, 0, 0, nullptr);
        SetViewportOrgEx(worldBuffer, 0, 0, nullptr);
        SetStretchBltMode(buffer, COLORONCOLOR);
        // StretchBlt's destination rectangle is in device pixels here. The main
        // buffer still has a canvas transform, which would scale this rectangle a
        // second time in large windows and shift the world under the avatar.
        SetMapMode(buffer, MM_TEXT);
        SetWindowOrgEx(buffer, 0, 0, nullptr);
        SetViewportOrgEx(buffer, 0, 0, nullptr);
        StretchBlt(buffer, offsetX, offsetY, viewWidth, viewHeight,
            worldBuffer, 0, 0, kCanvasWidth, kCanvasHeight, SRCCOPY);
        SelectObject(worldBuffer, oldWorldBitmap);
        DeleteObject(worldBitmap);
        DeleteDC(worldBuffer);

        // Use exactly the same 1280x720-to-window transform as the world blit.
        SetMapMode(buffer, MM_ANISOTROPIC);
        SetWindowExtEx(buffer, kCanvasWidth, kCanvasHeight, nullptr);
        SetViewportExtEx(buffer, viewWidth, viewHeight, nullptr);
        SetViewportOrgEx(buffer, offsetX, offsetY, nullptr);
        DrawPlayer(buffer, playerX_ - cameraX_, playerY_ - cameraY_, elapsedSeconds_);

        DrawOpenWorldHud(buffer, season_, gold_, objectiveStep_, fishCount_, playerX_, playerY_);
        DrawWorldControls(buffer);
        if (mapOpen_)
        {
            DrawWorldMapOverlay(buffer,season_,elapsedSeconds_,playerX_,playerY_);
        }
        else if (rodUpgradeOpen_)
        {
            DrawRodUpgrade(buffer,gold_,rodUpgradeLevel_,rareFishBonus_,rareBuffCatches_);
        }
        else
        {
            if (!dialogueOpen_ && !inventoryOpen_ && !paused_ && !shopOpen_ && !rodUpgradeOpen_)
                DrawMiniMap(buffer,season_,elapsedSeconds_,playerX_,playerY_);
            if (dialogueOpen_)
                DrawDialogue(buffer, dialogueNpc_, guideTalked_, fishCount_, firstFishSold_, decorBought_, gold_);
            if (inventoryOpen_)
                DrawInventory(buffer, lastFishName_, fishCount_, gold_, season_, fruitCounts_,
                    rodUpgradeLevel_,rareFishBonus_,rareBuffCatches_,lastFishRarity_);
            if (paused_)
                DrawPause(buffer,titleSaveFailed_);
            if (shopOpen_)
                DrawShop(buffer, gold_, fishCount_, fishSaleValue_, shopPage_, selectedOffer_, decorOwned_);
            if (toastSeconds_ > 0.0f && !dialogueOpen_ && !inventoryOpen_ && !paused_ && !shopOpen_ && !rodUpgradeOpen_)
            {
                RoundBox(buffer,380,112,902,157,C(37,55,51),C(191,164,112),12,1);
                RECT toast{ 390, 115, 892, 154 };
                Text(buffer, toastText_, toast, 16, FW_BOLD, C(248, 229, 185), DT_SINGLELINE | DT_VCENTER | DT_CENTER);
            }
        }
    }

    SetMapMode(buffer, MM_TEXT);
    SetViewportOrgEx(buffer, 0, 0, nullptr);
    BitBlt(target, 0, 0, clientWidth, clientHeight, buffer, 0, 0, SRCCOPY);
    SelectObject(buffer, oldBitmap);
    DeleteObject(bitmap);
    DeleteDC(buffer);
}

