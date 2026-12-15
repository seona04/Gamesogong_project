#pragma once
#include "NpcInteriorMode.h"

class HaeonShopMode final : public NpcInteriorMode
{
public:
    HaeonShopMode();

protected:
    void DrawBuildingDetails(HDC dc) const override;
    bool IsBlockedByFurniture(int x, int y) const override;
    int NpcX() const override { return 900; }
    int NpcY() const override { return 412; }
};
