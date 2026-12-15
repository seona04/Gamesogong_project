#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

class NpcInteriorMode
{
public:
    enum class Resident { Naru = 1, Haeon = 2, Dalsu = 3 };
    enum class ClickResult { None, Exit, Talk, TooFar };
    struct Snapshot
    {
        bool open = false;
        int playerX = 330;
        int playerY = 552;
        float elapsedSeconds = 0.0f;
    };

    explicit NpcInteriorMode(Resident resident);
    virtual ~NpcInteriorMode() = default;

    void Enter();
    void Close();
    Snapshot CaptureSnapshot() const;
    void RestoreSnapshot(const Snapshot& snapshot);
    bool IsOpen() const { return open_; }
    int ResidentId() const { return static_cast<int>(resident_); }
    bool IsPointerOnControl() const { return pointerOnControl_; }
    void Update(float deltaSeconds);
    void Draw(HDC target, int clientWidth, int clientHeight) const;
    bool HandleMouseMove(int clientX, int clientY, int clientWidth, int clientHeight);
    ClickResult HandleMouseClick(int clientX, int clientY, int clientWidth, int clientHeight);
    void HandleKeyDown(WPARAM key, bool isRepeat);
    void HandleKeyUp(WPARAM key);
    void ClearMovement();

protected:
    virtual void DrawBuildingDetails(HDC dc) const = 0;
    virtual bool IsBlockedByFurniture(int x, int y) const { (void)x; (void)y; return false; }
    virtual int NpcX() const = 0;
    virtual int NpcY() const = 0;

    static void Fill(HDC dc, int left, int top, int right, int bottom, COLORREF color);
    static void Frame(HDC dc, int left, int top, int right, int bottom, COLORREF color, int width = 1);
    static void Line(HDC dc, int x1, int y1, int x2, int y2, COLORREF color, int width = 1);
    static void Pixel(HDC dc, int x, int y, int size, COLORREF color);
    static void EllipseFill(HDC dc, int left, int top, int right, int bottom, COLORREF fill, COLORREF edge);
    static void RoundBox(HDC dc, RECT bounds, COLORREF fill, COLORREF edge, int radius = 9, int width = 1);
    static void Text(HDC dc, const wchar_t* value, RECT bounds, int size, int weight,
        COLORREF color, UINT format = DT_SINGLELINE | DT_VCENTER | DT_LEFT);

private:
    static constexpr int kCanvasWidth = 1280;
    static constexpr int kCanvasHeight = 720;
    Resident resident_;
    bool open_ = false;
    bool pointerOnControl_ = false;
    bool keys_[4]{};
    int playerX_ = 330;
    int playerY_ = 552;
    float elapsedSeconds_ = 0.0f;

    bool ToCanvas(int clientX, int clientY, int clientWidth, int clientHeight, int& canvasX, int& canvasY) const;
    bool IsPlayerNearNpc() const;
    void DrawRoom(HDC dc) const;
    void DrawResident(HDC dc, int x, int footY) const;
    void DrawPlayer(HDC dc, int x, int footY) const;
};
