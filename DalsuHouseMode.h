#pragma once
#include "NpcInteriorMode.h"

class DalsuHouseMode final : public NpcInteriorMode
{
public:
    DalsuHouseMode();

protected:
    void DrawBuildingDetails(HDC dc) const override;
    bool IsBlockedByFurniture(int x, int y) const override;
    int NpcX() const override { return 894; }
    int NpcY() const override { return 408; }
};
