#pragma once
#include "NpcInteriorMode.h"

class NaruHutMode final : public NpcInteriorMode
{
public:
    NaruHutMode();

protected:
    void DrawBuildingDetails(HDC dc) const override;
    bool IsBlockedByFurniture(int x, int y) const override;
    int NpcX() const override { return 850; }
    int NpcY() const override { return 410; }
};
