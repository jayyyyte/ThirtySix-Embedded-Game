#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "Services/app.h"
#include "sequence.h"
#include <string.h>

static App app;
static uint32_t framebuffer[PIXELS];

static bool mock_pwm(void *context, unsigned hz)
{
    (void)context;
    (void)hz;
    return true;
}

static unsigned keys(void)
{
    if (!GetActiveWindow()) return 0;
    const int codes[] = {VK_LEFT,VK_RIGHT,VK_UP,VK_DOWN,VK_SPACE,VK_RETURN};
    const unsigned mask[] = {MOVE_LEFT,MOVE_RIGHT,ROTATE,DOWN_PRESS,DROP,USER};
    unsigned result = 0;
    for (int i = 0; i < 6; ++i)
        if (GetAsyncKeyState(codes[i]) & 0x8000) result |= mask[i];
    return result;
}

static LRESULT CALLBACK process(HWND w, UINT message, WPARAM wp, LPARAM lp)
{
    switch (message) {
    case WM_TIMER:
        if (app_step(&app, GetTickCount(), keys)) InvalidateRect(w, NULL, FALSE);
        return 0;
    case WM_PRINTCLIENT:
    case WM_PAINT: {
        PAINTSTRUCT paint;
        HDC dc = message == WM_PAINT ? BeginPaint(w, &paint) : (HDC)wp;
        BITMAPINFO info = {.bmiHeader = {.biSize = sizeof(BITMAPINFOHEADER),
            .biWidth = SCREEN_W, .biHeight = -SCREEN_H, .biPlanes = 1, .biBitCount = 32}};
        int lines = StretchDIBits(dc, 0, 0, 480, 640, 0, 0, SCREEN_W, SCREEN_H,
                                  framebuffer, &info, DIB_RGB_COLORS, SRCCOPY);
        if (message == WM_PRINTCLIENT) return lines > 0;
        EndPaint(w, &paint);
        return 0;
    }
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcA(w, message, wp, lp);
}

int WINAPI WinMain(HINSTANCE instance, HINSTANCE previous, LPSTR args, int show)
{
    (void)previous;
    static uint32_t seed = HOST_SEED;
    app_init(&app, (RandomSource){host_word, &seed}, mock_pwm, NULL, framebuffer, NO_FAULT);
    WNDCLASSA wc = {.lpfnWndProc = process, .hInstance = instance,
                    .hCursor = LoadCursor(NULL, IDC_ARROW), .lpszClassName = "ThirtySix"};
    if (!RegisterClassA(&wc)) return 1;
    DWORD style = WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT bounds = {0,0,480,640};
    AdjustWindowRect(&bounds, style, FALSE);
    HWND window = CreateWindowA(wc.lpszClassName, "DROP 36  |  Enter to start or pause  |  Space to drop",
        style, CW_USEDEFAULT, CW_USEDEFAULT, bounds.right - bounds.left,
        bounds.bottom - bounds.top, NULL, NULL, instance, NULL);
    if (!window || !SetTimer(window, 1, 10, NULL)) return 1;
    if (!strcmp(args, "--smoke")) {
        HDC dc = CreateCompatibleDC(NULL);
        HBITMAP bitmap = CreateBitmap(480, 640, 1, 32, NULL);
        HGDIOBJ old = SelectObject(dc, bitmap);
        int copied = dc ? SendMessageA(window, WM_PRINTCLIENT, (WPARAM)dc, PRF_CLIENT) == 1 : 0;
        if (old) SelectObject(dc, old);
        DeleteObject(bitmap);
        DeleteDC(dc);
        DestroyWindow(window);
        return copied ? 0 : 2;
    }
    ShowWindow(window, show);
    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0) > 0) DispatchMessage(&msg);
    return 0;
}
