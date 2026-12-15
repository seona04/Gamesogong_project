#include "NpcInteriorMode.h"

#include <algorithm>
#include <cmath>

namespace
{
    constexpr int kCanvasWidth = 1280;
    constexpr int kCanvasHeight = 720;
    const RECT kExitBounds{ 1051, 47, 1233, 101 };

    bool Inside(int x, int y, RECT bounds)
    {
        return x >= bounds.left && x <= bounds.right && y >= bounds.top && y <= bounds.bottom;
    }
}

NpcInteriorMode::NpcInteriorMode(Resident resident) : resident_(resident) {}

void NpcInteriorMode::Enter()
{
    open_ = true;
    pointerOnControl_ = false;
    playerX_ = 330;
    playerY_ = 552;
    ClearMovement();
}

void NpcInteriorMode::Close()
{
    open_ = false;
    pointerOnControl_ = false;
    ClearMovement();
}

NpcInteriorMode::Snapshot NpcInteriorMode::CaptureSnapshot() const
{
    Snapshot snapshot{};
    snapshot.open=open_;
    snapshot.playerX=playerX_;
    snapshot.playerY=playerY_;
    snapshot.elapsedSeconds=elapsedSeconds_;
    return snapshot;
}

void NpcInteriorMode::RestoreSnapshot(const Snapshot& snapshot)
{
    open_=snapshot.open;
    pointerOnControl_=false;
    playerX_=std::clamp(snapshot.playerX,132,1148);
    playerY_=std::clamp(snapshot.playerY,297,620);
    elapsedSeconds_=snapshot.elapsedSeconds;
    ClearMovement();
}

void NpcInteriorMode::ClearMovement()
{
    for (bool& key : keys_)
        key = false;
}

void NpcInteriorMode::Update(float deltaSeconds)
{
    if (!open_)
        return;
    elapsedSeconds_ += deltaSeconds;
    float dx = (keys_[3] ? 1.0f : 0.0f) - (keys_[1] ? 1.0f : 0.0f);
    float dy = (keys_[2] ? 1.0f : 0.0f) - (keys_[0] ? 1.0f : 0.0f);
    if (dx == 0.0f && dy == 0.0f)
        return;
    if (dx != 0.0f && dy != 0.0f)
    {
        dx *= 0.7071f;
        dy *= 0.7071f;
    }

    constexpr float speed = 205.0f;
    const int nextX = playerX_ + static_cast<int>(dx * speed * deltaSeconds);
    const int nextY = playerY_ + static_cast<int>(dy * speed * deltaSeconds);
    auto blocked = [this](int x, int y)
    {
        return x < 132 || x > 1148 || y < 297 || y > 620 || IsBlockedByFurniture(x, y);
    };
    if (!blocked(nextX, playerY_)) playerX_ = nextX;
    if (!blocked(playerX_, nextY)) playerY_ = nextY;
}

bool NpcInteriorMode::ToCanvas(int clientX, int clientY, int clientWidth, int clientHeight,
    int& canvasX, int& canvasY) const
{
    if (clientWidth <= 0 || clientHeight <= 0)
        return false;
    const float scale = std::min(clientWidth / static_cast<float>(kCanvasWidth),
        clientHeight / static_cast<float>(kCanvasHeight));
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

bool NpcInteriorMode::IsPlayerNearNpc() const
{
    const int dx = playerX_ - NpcX();
    const int dy = playerY_ - NpcY();
    return dx * dx + dy * dy <= 190 * 190;
}

bool NpcInteriorMode::HandleMouseMove(int clientX, int clientY, int clientWidth, int clientHeight)
{
    int x = 0, y = 0;
    if (!open_ || !ToCanvas(clientX, clientY, clientWidth, clientHeight, x, y))
    {
        pointerOnControl_ = false;
        return false;
    }
    const RECT npcBounds{ NpcX() - 54, NpcY() - 112, NpcX() + 54, NpcY() + 9 };
    pointerOnControl_ = Inside(x, y, kExitBounds) || Inside(x, y, npcBounds);
    return pointerOnControl_;
}

NpcInteriorMode::ClickResult NpcInteriorMode::HandleMouseClick(int clientX, int clientY,
    int clientWidth, int clientHeight)
{
    int x = 0, y = 0;
    if (!open_ || !ToCanvas(clientX, clientY, clientWidth, clientHeight, x, y))
        return ClickResult::None;
    if (Inside(x, y, kExitBounds) || Inside(x, y, RECT{ 568, 620, 712, 680 }))
        return ClickResult::Exit;

    const RECT npcBounds{ NpcX() - 54, NpcY() - 112, NpcX() + 54, NpcY() + 9 };
    if (!Inside(x, y, npcBounds))
        return ClickResult::None;
    ClearMovement();
    return IsPlayerNearNpc() ? ClickResult::Talk : ClickResult::TooFar;
}

void NpcInteriorMode::HandleKeyDown(WPARAM key, bool isRepeat)
{
    (void)isRepeat;
    if (!open_)
        return;
    if (key == 'W' || key == VK_UP) keys_[0] = true;
    if (key == 'A' || key == VK_LEFT) keys_[1] = true;
    if (key == 'S' || key == VK_DOWN) keys_[2] = true;
    if (key == 'D' || key == VK_RIGHT) keys_[3] = true;
}

void NpcInteriorMode::HandleKeyUp(WPARAM key)
{
    if (key == 'W' || key == VK_UP) keys_[0] = false;
    if (key == 'A' || key == VK_LEFT) keys_[1] = false;
    if (key == 'S' || key == VK_DOWN) keys_[2] = false;
    if (key == 'D' || key == VK_RIGHT) keys_[3] = false;
}

void NpcInteriorMode::Fill(HDC dc, int left, int top, int right, int bottom, COLORREF color)
{
    RECT bounds{ left, top, right, bottom };
    SetDCBrushColor(dc, color);
    FillRect(dc, &bounds, static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
}

void NpcInteriorMode::Frame(HDC dc, int left, int top, int right, int bottom, COLORREF color, int width)
{
    HPEN pen = CreatePen(PS_SOLID, width, color);
    HGDIOBJ oldPen = SelectObject(dc, pen);
    HGDIOBJ oldBrush = SelectObject(dc, GetStockObject(NULL_BRUSH));
    Rectangle(dc, left, top, right, bottom);
    SelectObject(dc, oldBrush);
    SelectObject(dc, oldPen);
    DeleteObject(pen);
}

void NpcInteriorMode::Line(HDC dc, int x1, int y1, int x2, int y2, COLORREF color, int width)
{
    HPEN pen = CreatePen(PS_SOLID, width, color);
    HGDIOBJ oldPen = SelectObject(dc, pen);
    MoveToEx(dc, x1, y1, nullptr);
    LineTo(dc, x2, y2);
    SelectObject(dc, oldPen);
    DeleteObject(pen);
}

void NpcInteriorMode::Pixel(HDC dc, int x, int y, int size, COLORREF color)
{
    Fill(dc, x, y, x + size, y + size, color);
}

void NpcInteriorMode::EllipseFill(HDC dc, int left, int top, int right, int bottom, COLORREF fill, COLORREF edge)
{
    HBRUSH brush = CreateSolidBrush(fill);
    HPEN pen = CreatePen(PS_SOLID, 1, edge);
    HGDIOBJ oldBrush = SelectObject(dc, brush);
    HGDIOBJ oldPen = SelectObject(dc, pen);
    Ellipse(dc, left, top, right, bottom);
    SelectObject(dc, oldPen);
    SelectObject(dc, oldBrush);
    DeleteObject(pen);
    DeleteObject(brush);
}

void NpcInteriorMode::RoundBox(HDC dc, RECT bounds, COLORREF fill, COLORREF edge, int radius, int width)
{
    HBRUSH brush = CreateSolidBrush(fill);
    HPEN pen = CreatePen(PS_SOLID, width, edge);
    HGDIOBJ oldBrush = SelectObject(dc, brush);
    HGDIOBJ oldPen = SelectObject(dc, pen);
    RoundRect(dc, bounds.left, bounds.top, bounds.right, bounds.bottom, radius, radius);
    SelectObject(dc, oldPen);
    SelectObject(dc, oldBrush);
    DeleteObject(pen);
    DeleteObject(brush);
}

void NpcInteriorMode::Text(HDC dc, const wchar_t* value, RECT bounds, int size, int weight,
    COLORREF color, UINT format)
{
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, color);
    HFONT font = CreateFontW(-size, 0, 0, 0, weight, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
        DEFAULT_PITCH | FF_DONTCARE, L"Malgun Gothic");
    HGDIOBJ oldFont = SelectObject(dc, font);
    DrawTextW(dc, value, -1, &bounds, format);
    SelectObject(dc, oldFont);
    DeleteObject(font);
}

void NpcInteriorMode::DrawRoom(HDC dc) const
{
    Fill(dc, 0, 0, kCanvasWidth, kCanvasHeight, RGB(19, 29, 31));
    Fill(dc, 40, 25, 1240, 672, RGB(56, 44, 38));
    Fill(dc, 55, 40, 1225, 658, RGB(91, 68, 50));
    Fill(dc, 67, 52, 1213, 430, RGB(126, 91, 64));
    for (int x = 80; x < 1210; x += 70)
    {
        Fill(dc, x, 55, x + 3, 426, RGB(95, 68, 50));
        Line(dc, x + 8, 72, x + 8, 410, RGB(143, 105, 73), 1);
    }
    Fill(dc, 67, 421, 1213, 442, RGB(65, 49, 39));
    Fill(dc, 67, 438, 1213, 646, RGB(148, 101, 62));
    for (int y = 450; y < 642; y += 34)
    {
        Fill(dc, 68, y, 1212, y + 25, (y / 34) % 2 ? RGB(157, 109, 67) : RGB(139, 94, 59));
        Line(dc, 70, y + 26, 1210, y + 26, RGB(91, 62, 45), 2);
        for (int x = 110 + ((y / 34) % 2) * 47; x < 1200; x += 190)
            Line(dc, x, y, x, y + 24, RGB(112, 76, 52), 1);
    }
    Fill(dc, 48, 34, 1218, 52, RGB(52, 42, 37));
    Fill(dc, 48, 426, 1218, 444, RGB(58, 44, 37));
    Frame(dc, 39, 24, 1241, 674, RGB(213, 172, 111), 4);

    Fill(dc, 120, 104, 370, 302, RGB(54, 41, 35));
    Fill(dc, 133, 117, 357, 288, RGB(139, 203, 207));
    Fill(dc, 137, 198, 353, 283, RGB(44, 132, 150));
    Fill(dc, 137, 141, 353, 190, RGB(181, 223, 208));
    Line(dc, 140, 193, 350, 193, RGB(238, 222, 171), 3);
    Line(dc, 245, 119, 245, 287, RGB(103, 70, 48), 8);
    Line(dc, 136, 202, 354, 202, RGB(103, 70, 48), 8);
    Frame(dc, 117, 101, 373, 305, RGB(228, 187, 122), 5);
    Fill(dc, 103, 302, 388, 316, RGB(115, 77, 48));
    DrawBuildingDetails(dc);

    Fill(dc, 571, 546, 709, 646, RGB(56, 41, 34));
    Fill(dc, 580, 554, 700, 645, RGB(116, 73, 48));
    for (int plank = 0; plank < 6; ++plank)
        Line(dc, 586 + plank * 19, 560, 586 + plank * 19, 639, RGB(151, 101, 62), 2);
    Frame(dc, 574, 550, 706, 649, RGB(220, 177, 113), 4);
    EllipseFill(dc, 683, 596, 691, 604, RGB(245, 203, 112), RGB(94, 66, 43));

    DrawResident(dc, NpcX(), NpcY());
    DrawPlayer(dc, playerX_, playerY_);

    RECT title{ 76, 58, 430, 91 };
    const wchar_t* roomTitle = resident_ == Resident::Naru ? L"나루의 강가 낚시 오두막" :
        (resident_ == Resident::Haeon ? L"해온의 어물전" : L"달수의 등대지기 집");
    RoundBox(dc, RECT{ 72, 54, 441, 96 }, RGB(44, 54, 47), RGB(225, 188, 126), 8, 2);
    Text(dc, roomTitle, title, 17, FW_BOLD, RGB(255, 230, 182), DT_SINGLELINE | DT_VCENTER | DT_LEFT);
    RoundBox(dc, kExitBounds, RGB(77, 61, 43), RGB(232, 194, 129), 9, 2);
    RECT exitText{ 1059, 51, 1225, 98 };
    Text(dc, L"문 밖으로", exitText, 16, FW_BOLD, RGB(255, 235, 192), DT_SINGLELINE | DT_VCENTER | DT_CENTER);

    if (IsPlayerNearNpc())
    {
        RECT prompt{ NpcX() - 95, NpcY() - 147, NpcX() + 95, NpcY() - 119 };
        RoundBox(dc, RECT{ prompt.left - 4, prompt.top - 2, prompt.right + 4, prompt.bottom + 2 },
            RGB(39, 52, 48), RGB(223, 190, 128), 7, 1);
        Text(dc, L"클릭해 대화", prompt, 13, FW_BOLD, RGB(255, 231, 184), DT_SINGLELINE | DT_VCENTER | DT_CENTER);
    }
    RECT controls{ 168, 617, 1114, 650 };
    Text(dc, L"WASD 이동  ·  가까이 다가가 NPC 클릭  ·  오른쪽 위 문을 클릭해 나가기",
        controls, 14, FW_BOLD, RGB(247, 225, 182), DT_SINGLELINE | DT_VCENTER | DT_CENTER);
}

void NpcInteriorMode::DrawResident(HDC dc, int x, int footY) const
{
    const bool naru = resident_ == Resident::Naru;
    const bool haeon = resident_ == Resident::Haeon;
    const COLORREF skin = RGB(224, 174, 126);
    const COLORREF coat = naru ? RGB(48, 132, 133) : (haeon ? RGB(154, 94, 62) : RGB(54, 75, 104));
    const COLORREF hair = naru ? RGB(92, 60, 43) : (haeon ? RGB(78, 53, 41) : RGB(44, 54, 67));
    const COLORREF trim = naru ? RGB(231, 192, 105) : (haeon ? RGB(218, 193, 151) : RGB(138, 180, 183));
    EllipseFill(dc, x - 26, footY - 1, x + 26, footY + 8, RGB(54, 62, 49), RGB(54, 62, 49));
    Fill(dc, x - 15, footY - 31, x - 4, footY - 2, RGB(53, 58, 63));
    Fill(dc, x + 4, footY - 31, x + 15, footY - 2, RGB(53, 58, 63));
    Fill(dc, x - 21, footY - 34, x - 1, footY - 27, RGB(66, 46, 36));
    Fill(dc, x + 1, footY - 34, x + 22, footY - 27, RGB(66, 46, 36));
    Fill(dc, x - 25, footY - 86, x + 25, footY - 32, coat);
    Fill(dc, x - 31, footY - 79, x - 23, footY - 47, coat);
    Fill(dc, x + 23, footY - 79, x + 31, footY - 47, coat);
    Fill(dc, x - 8, footY - 82, x + 8, footY - 35, trim);
    Fill(dc, x - 15, footY - 115, x + 15, footY - 84, skin);
    Fill(dc, x - 19, footY - 120, x + 19, footY - 109, hair);
    if (naru)
    {
        Fill(dc, x - 22, footY - 124, x + 22, footY - 116, trim);
        Fill(dc, x - 12, footY - 94, x + 12, footY - 83, RGB(201, 193, 171));
    }
    else if (haeon)
    {
        Fill(dc, x - 15, footY - 126, x + 14, footY - 119, RGB(168, 103, 64));
        Fill(dc, x - 19, footY - 51, x + 19, footY - 39, RGB(73, 88, 67));
    }
    else
    {
        Fill(dc, x - 17, footY - 128, x + 17, footY - 119, RGB(46, 56, 72));
        Line(dc, x + 30, footY - 9, x + 35, footY - 88, RGB(117, 80, 52), 3);
        EllipseFill(dc, x + 29, footY - 100, x + 42, footY - 87, RGB(247, 207, 116), RGB(100, 78, 49));
    }
    Pixel(dc, x - 7, footY - 103, 3, RGB(42, 43, 41));
    Pixel(dc, x + 5, footY - 103, 3, RGB(42, 43, 41));
    Fill(dc, x - 42, footY + 8, x + 43, footY + 13, RGB(36, 41, 37));
}

void NpcInteriorMode::DrawPlayer(HDC dc, int x, int footY) const
{
    const int bob = static_cast<int>(std::sin(elapsedSeconds_ * 3.0f) * 1.0f);
    EllipseFill(dc, x - 24, footY - 1, x + 24, footY + 7, RGB(53, 63, 47), RGB(53, 63, 47));
    Fill(dc, x - 14, footY - 29 + bob, x - 3, footY - 2, RGB(52, 56, 65));
    Fill(dc, x + 3, footY - 29 + bob, x + 14, footY - 2, RGB(52, 56, 65));
    Fill(dc, x - 20, footY - 34 + bob, x - 1, footY - 26, RGB(65, 46, 36));
    Fill(dc, x + 1, footY - 34 + bob, x + 20, footY - 26, RGB(65, 46, 36));
    Fill(dc, x - 23, footY - 79 + bob, x + 23, footY - 32 + bob, RGB(58, 125, 157));
    Fill(dc, x - 30, footY - 72 + bob, x - 21, footY - 43 + bob, RGB(58, 125, 157));
    Fill(dc, x + 21, footY - 72 + bob, x + 30, footY - 43 + bob, RGB(58, 125, 157));
    Fill(dc, x - 8, footY - 75 + bob, x + 8, footY - 35 + bob, RGB(239, 221, 174));
    Fill(dc, x - 14, footY - 108 + bob, x + 14, footY - 78 + bob, RGB(226, 177, 133));
    Fill(dc, x - 18, footY - 115 + bob, x + 18, footY - 105 + bob, RGB(91, 65, 46));
    Pixel(dc, x - 7, footY - 96 + bob, 3, RGB(41, 43, 43));
    Pixel(dc, x + 5, footY - 96 + bob, 3, RGB(41, 43, 43));
}

void NpcInteriorMode::Draw(HDC target, int clientWidth, int clientHeight) const
{
    if (!open_ || clientWidth <= 0 || clientHeight <= 0)
        return;
    HDC buffer = CreateCompatibleDC(target);
    HBITMAP bitmap = CreateCompatibleBitmap(target, clientWidth, clientHeight);
    HGDIOBJ oldBitmap = SelectObject(buffer, bitmap);
    Fill(buffer, 0, 0, clientWidth, clientHeight, RGB(16, 27, 30));
    const float scale = std::min(clientWidth / static_cast<float>(kCanvasWidth),
        clientHeight / static_cast<float>(kCanvasHeight));
    const int viewWidth = static_cast<int>(kCanvasWidth * scale);
    const int viewHeight = static_cast<int>(kCanvasHeight * scale);
    const int offsetX = (clientWidth - viewWidth) / 2;
    const int offsetY = (clientHeight - viewHeight) / 2;
    SetMapMode(buffer, MM_ANISOTROPIC);
    SetWindowExtEx(buffer, kCanvasWidth, kCanvasHeight, nullptr);
    SetViewportExtEx(buffer, viewWidth, viewHeight, nullptr);
    SetViewportOrgEx(buffer, offsetX, offsetY, nullptr);
    DrawRoom(buffer);
    SetMapMode(buffer, MM_TEXT);
    SetViewportOrgEx(buffer, 0, 0, nullptr);
    BitBlt(target, 0, 0, clientWidth, clientHeight, buffer, 0, 0, SRCCOPY);
    SelectObject(buffer, oldBitmap);
    DeleteObject(bitmap);
    DeleteDC(buffer);
}
