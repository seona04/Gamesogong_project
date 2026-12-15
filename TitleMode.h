#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

enum class TitleAction
{
    None,
    StartGame,
    Quit
};

enum class GameSeason
{
    Spring,
    Summer,
    Autumn,
    Winter
};

class TitleMode
{
public:
    void Update(float deltaSeconds);
    void ReturnToTitle();
    void Draw(HDC target, int clientWidth, int clientHeight) const;
    void HandleMouseMove(int clientX, int clientY, int clientWidth, int clientHeight);
    TitleAction HandleMouseClick(int clientX, int clientY, int clientWidth, int clientHeight);
    bool IsPointerOnControl() const { return pointerOnControl_; }
    GameSeason GetSelectedSeason() const { return selectedSeason_; }

private:
    float elapsedSeconds_ = 0.0f;
    float noticeSeconds_ = 0.0f;
    int hoverControl_ = 0;
    bool settingsOpen_ = false;
    bool seasonSelectionOpen_ = false;
    bool explanationOpen_ = false;
    bool musicEnabled_ = true;
    bool effectsEnabled_ = true;
    bool pointerOnControl_ = false;
    GameSeason selectedSeason_ = GameSeason::Spring;
    GameSeason previewSeason_ = GameSeason::Spring;

    int ControlAt(int x, int y) const;
    bool ToCanvas(int clientX, int clientY, int clientWidth, int clientHeight, int& canvasX, int& canvasY) const;
};
