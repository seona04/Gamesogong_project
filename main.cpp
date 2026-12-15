#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <windowsx.h>
#include <chrono>

#include "TitleMode.h"
#include "WorldMode.h"

namespace
{
    constexpr wchar_t kWindowClass[] = L"GamesogongTitleWindow";
    constexpr wchar_t kWindowTitle[] = L"물비늘의 섬 - 타이틀";
    constexpr int kClientWidth = 1280;
    constexpr int kClientHeight = 720;
    constexpr UINT_PTR kFrameTimer = 1;

    TitleMode g_titleMode;
    WorldMode g_worldMode;
    bool g_gameStarted = false;
    std::chrono::steady_clock::time_point g_previousFrame;

    LRESULT CALLBACK WindowProcedure(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
    {
        switch (message)
        {
        case WM_CREATE:
            g_previousFrame = std::chrono::steady_clock::now();
            SetTimer(window, kFrameTimer, 16, nullptr);
            return 0;

        case WM_TIMER:
            if (wParam == kFrameTimer)
            {
                const auto now = std::chrono::steady_clock::now();
                float deltaSeconds = std::chrono::duration<float>(now - g_previousFrame).count();
                g_previousFrame = now;
                if (deltaSeconds > 0.05f)
                    deltaSeconds = 0.05f;
                if (g_gameStarted)
                    g_worldMode.Update(deltaSeconds);
                else
                    g_titleMode.Update(deltaSeconds);
                InvalidateRect(window, nullptr, FALSE);
            }
            return 0;

        case WM_MOUSEMOVE:
        {
            const int x = GET_X_LPARAM(lParam);
            const int y = GET_Y_LPARAM(lParam);
            RECT client{};
            GetClientRect(window, &client);
            bool pointerOnControl = false;
            if (g_gameStarted)
            {
                g_worldMode.HandleMouseMove(x, y, client.right, client.bottom);
                pointerOnControl = g_worldMode.IsPointerOnControl();
            }
            else
            {
                g_titleMode.HandleMouseMove(x, y, client.right, client.bottom);
                pointerOnControl = g_titleMode.IsPointerOnControl();
            }
            SetCursor(LoadCursorW(nullptr, pointerOnControl ? IDC_HAND : IDC_ARROW));
            return 0;
        }

        case WM_LBUTTONUP:
        {
            RECT client{};
            GetClientRect(window, &client);
            if (g_gameStarted)
            {
                g_worldMode.HandleMouseClick(
                    GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam), client.right, client.bottom);
                if (g_worldMode.ConsumeReturnToTitleRequest())
                {
                    g_titleMode.ReturnToTitle();
                    g_gameStarted = false;
                }
            }
            else
            {
                const TitleAction action = g_titleMode.HandleMouseClick(
                    GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam), client.right, client.bottom);
                if (action == TitleAction::Quit)
                    DestroyWindow(window);
                else if (action == TitleAction::StartGame)
                {
                    g_worldMode.Begin(g_titleMode.GetSelectedSeason());
                    g_gameStarted = true;
                }
            }
            InvalidateRect(window, nullptr, FALSE);
            return 0;
        }

        case WM_KEYDOWN:
            if (g_gameStarted)
            {
                const bool isRepeat = (lParam & (1LL << 30)) != 0;
                g_worldMode.HandleKeyDown(wParam, isRepeat);
                InvalidateRect(window, nullptr, FALSE);
                return 0;
            }
            break;

        case WM_KEYUP:
            if (g_gameStarted)
            {
                g_worldMode.HandleKeyUp(wParam);
                InvalidateRect(window, nullptr, FALSE);
                return 0;
            }
            break;

        case WM_KILLFOCUS:
            g_worldMode.ClearInput();
            return 0;

        case WM_PAINT:
        {
            PAINTSTRUCT paint{};
            HDC dc = BeginPaint(window, &paint);
            RECT client{};
            GetClientRect(window, &client);
            if (g_gameStarted)
                g_worldMode.Draw(dc, client.right, client.bottom);
            else
                g_titleMode.Draw(dc, client.right, client.bottom);
            EndPaint(window, &paint);
            return 0;
        }

        case WM_ERASEBKGND:
            return 1;

        case WM_CLOSE:
            if (g_gameStarted)
                g_worldMode.SaveProgress();
            DestroyWindow(window);
            return 0;

        case WM_DESTROY:
            KillTimer(window, kFrameTimer);
            PostQuitMessage(0);
            return 0;
        }

        return DefWindowProcW(window, message, wParam, lParam);
    }
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int)
{
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

    WNDCLASSEXW windowClass{};
    windowClass.cbSize = sizeof(windowClass);
    windowClass.style = CS_HREDRAW | CS_VREDRAW;
    windowClass.lpfnWndProc = WindowProcedure;
    windowClass.hInstance = instance;
    windowClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    windowClass.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
    windowClass.hIconSm = windowClass.hIcon;
    windowClass.lpszClassName = kWindowClass;
    if (!RegisterClassExW(&windowClass))
        return 1;

    const DWORD style = WS_OVERLAPPEDWINDOW;
    RECT windowRect{ 0, 0, kClientWidth, kClientHeight };
    AdjustWindowRect(&windowRect, style, FALSE);
    const int windowWidth = windowRect.right - windowRect.left;
    const int windowHeight = windowRect.bottom - windowRect.top;
    const int screenX = (GetSystemMetrics(SM_CXSCREEN) - windowWidth) / 2;
    const int screenY = (GetSystemMetrics(SM_CYSCREEN) - windowHeight) / 2;

    HWND window = CreateWindowExW(
        0, kWindowClass, kWindowTitle, style,
        screenX, screenY, windowWidth, windowHeight,
        nullptr, nullptr, instance, nullptr);
    if (!window)
        return 1;

    ShowWindow(window, SW_MAXIMIZE);
    UpdateWindow(window);

    MSG message{};
    while (GetMessageW(&message, nullptr, 0, 0) > 0)
    {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    return static_cast<int>(message.wParam);
}
