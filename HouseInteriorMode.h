#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include "TitleMode.h"

enum class HomeDecorKind
{
    Bed,
    Chair,
    Rug,
    Wardrobe,
    Lamp,
    Aquarium,
    Table,
    WallArt,
    Curtain,
    Wallpaper,
    Flooring
};

struct HomeDecorItem
{
    const wchar_t* name;
    const wchar_t* style;
    const wchar_t* note;
    const wchar_t* category;
    int price;
    HomeDecorKind kind;
    COLORREF mainColor;
    COLORREF trimColor;
    COLORREF patternColor;
    int pattern;
};

constexpr int kHomeDecorItemCount = 26;
constexpr int kHouseFurnitureCount = 18;
extern const HomeDecorItem kHomeDecorItems[kHomeDecorItemCount];

class HouseInteriorMode
{
public:
    struct Placement
    {
        int itemIndex = -1;
        int x = 0;
        int y = 0;
    };

    struct Snapshot
    {
        static constexpr int MaxPlacements = 64;
        bool open = false;
        float elapsedSeconds = 0.0f;
        int wallpaperItem = -1;
        int flooringItem = -1;
        int placementCount = 0;
        Placement placements[MaxPlacements]{};
    };

    enum class Tab { Furniture, Wallpaper, Flooring };

    void Enter();
    void Reset();
    void Close();
    Snapshot CaptureSnapshot() const;
    void RestoreSnapshot(const Snapshot& snapshot);
    bool IsOpen() const { return open_; }
    bool IsPointerOnControl() const { return pointerOnControl_; }
    void Update(float deltaSeconds);
    void Draw(HDC target, int clientWidth, int clientHeight, const int* ownedItems, int gold) const;
    void HandleMouseMove(int clientX, int clientY, int clientWidth, int clientHeight);
    void HandleMouseClick(int clientX, int clientY, int clientWidth, int clientHeight, const int* ownedItems);

private:
    static constexpr int kMaxPlacements = Snapshot::MaxPlacements;

    bool open_ = false;
    bool pointerOnControl_ = false;
    float elapsedSeconds_ = 0.0f;
    int furniturePage_ = 0;
    int selectedItem_ = -1;
    int movingPlacement_ = -1;
    int wallpaperItem_ = -1;
    int flooringItem_ = -1;
    int placementCount_ = 0;
    Tab tab_ = Tab::Furniture;
    Placement placements_[kMaxPlacements]{};
    const wchar_t* statusText_ = L"가구를 고른 뒤 방 안을 클릭해 원하는 곳에 놓으세요.";

    bool ToCanvas(int clientX, int clientY, int clientWidth, int clientHeight, int& canvasX, int& canvasY) const;
    int PlacedCount(int itemIndex) const;
    int FindPlacementAt(int x, int y) const;
    bool CanPlaceAt(int itemIndex, int x, int y) const;
    bool PlacementOverlaps(int itemIndex, int x, int y, int ignoredPlacement = -1) const;
    void RemovePlacement(int index);
};
