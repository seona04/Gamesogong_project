#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

enum class TitleAction
{
    None,
    Quit
};

class TitleMode
{
public:
    void Update(float deltaSeconds);
    void Draw(HDC target, int clientWidth, int clientHeight) const;
    void HandleMouseMove(int clientX, int clientY, int clientWidth, int clientHeight);
    TitleAction HandleMouseClick(int clientX, int clientY, int clientWidth, int clientHeight);
    bool IsPointerOnControl() const { return pointerOnControl_; }

private:
    float elapsedSeconds_ = 0.0f;
    float noticeSeconds_ = 0.0f;
    int hoverControl_ = 0;
    bool settingsOpen_ = false;
    bool musicEnabled_ = true;
    bool effectsEnabled_ = true;
    bool pointerOnControl_ = false;

    int ControlAt(int x, int y) const;
    bool ToCanvas(int clientX, int clientY, int clientWidth, int clientHeight, int& canvasX, int& canvasY) const;
};
