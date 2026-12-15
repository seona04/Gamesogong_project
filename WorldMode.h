#pragma once

#include "TitleMode.h"
#include "HouseInteriorMode.h"
#include "NaruHutMode.h"
#include "HaeonShopMode.h"
#include "DalsuHouseMode.h"

class WorldMode
{
public:
    enum class Npc
    {
        None,
        Naru,
        Haeon,
        Dalsu
    };

    enum class FishingState
    {
        Idle,
        Waiting,
        Bite,
        Fighting,
        Caught
    };

    enum class WaterZone
    {
        None,
        River,
        Sea
    };

    void Begin(GameSeason season);
    void Update(float deltaSeconds);
    void Draw(HDC target, int clientWidth, int clientHeight) const;
    void HandleMouseMove(int clientX, int clientY, int clientWidth, int clientHeight);
    void HandleMouseClick(int clientX, int clientY, int clientWidth, int clientHeight);
    void HandleKeyDown(WPARAM key, bool isRepeat);
    void HandleKeyUp(WPARAM key);
    void ClearInput();
    bool SaveProgress() const;
    bool ConsumeReturnToTitleRequest();
    bool IsPointerOnControl() const { return pointerOnControl_; }

private:
    GameSeason season_ = GameSeason::Spring;
    float elapsedSeconds_ = 0.0f;
    float fishingTimer_ = 0.0f;
    float fishProgress_ = 0.0f;
    float lineTension_ = 0.0f;
    float fightSurgeTimer_ = 0.0f;
    float fightSurgeSeconds_ = 0.0f;
    float fishingClickPulse_ = 0.0f;
    float toastSeconds_ = 0.0f;
    float autosaveSeconds_ = 0.0f;
    int playerX_ = 500;
    int playerY_ = 480;
    int cameraX_ = 0;
    int cameraY_ = 0;
    int bobberX_ = 0;
    int bobberY_ = 0;
    int fishCount_ = 0;
    int fishSaleValue_ = 0;
    int lastFishRarity_ = 0;
    int rodUpgradeLevel_ = 0;
    int gold_ = 0;
    int objectiveStep_ = 0;
    int shopPage_ = 0;
    int selectedOffer_ = 0;
    int decorOwned_[kHomeDecorItemCount]{};
    int fruitCounts_[12]{};
    int rareFishBonus_ = 0;
    int rareBuffCatches_ = 0;
    unsigned int fishRngState_ = 0x6D2B79F5u;
    int activeBuildingId_ = 0;
    bool fruitHarvested_[12]{};
    bool keys_[4]{};
    bool guideTalked_ = false;
    bool firstFishSold_ = false;
    bool decorBought_ = false;
    bool paused_ = false;
    bool inventoryOpen_ = false;
    bool dialogueOpen_ = false;
    bool shopOpen_ = false;
    bool rodUpgradeOpen_ = false;
    bool insideHome_ = false;
    bool insideNpcBuilding_ = false;
    bool mapOpen_ = false;
    bool pointerOnControl_ = false;
    bool dialogueAfterSale_ = false;
    bool fishingReelHeld_ = false;
    bool hasCaughtFish_ = false;
    bool sessionStarted_ = false;
    bool returnToTitleRequested_ = false;
    bool titleSaveFailed_ = false;
    FishingState fishingState_ = FishingState::Idle;
    WaterZone fishingZone_ = WaterZone::None;
    WaterZone lastFishZone_ = WaterZone::None;
    Npc dialogueNpc_ = Npc::None;
    HouseInteriorMode houseInterior_;
    NaruHutMode naruHut_;
    HaeonShopMode haeonShop_;
    DalsuHouseMode dalsuHouse_;
    const wchar_t* toastText_ = L"";
    const wchar_t* lastFishName_ = L"";

    bool ToCanvas(int clientX, int clientY, int clientWidth, int clientHeight, int& canvasX, int& canvasY) const;
    WaterZone WaterAt(int x, int y) const;
    int BuildingAt(int x, int y) const;
    int FruitPatchAt(int x, int y) const;
    int RollFishRarity();
    bool IsNearBuildingEntrance(int building) const;
    void HandlePauseClick(int canvasX,int canvasY);
    NpcInteriorMode* ActiveNpcInterior();
    const NpcInteriorMode* ActiveNpcInterior() const;
    bool LoadSeasonProgress();
    void UpdateCamera();
    void Notify(const wchar_t* message, float seconds = 3.0f);
    void OpenDialogue(Npc npc);
    void TwitchFishingLine();
    void HookFish();
    void PumpFish();
    void LandFish();
    void LeaveFishing(const wchar_t* message);
};
