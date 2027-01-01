// Text on the screen. Original file: C:\libraries\dxdraw\Font.cpp. The names are ours.
#include "font.h"

#include <stdarg.h>
#include <stdio.h>
#include <windows.h>

#include <ddraw.h>

#include "initlib.h"
#include "surface.h"

#define SOURCE "C:\\libraries\\dxdraw\\Font.cpp"

const int ERROR_NO_SCREEN = 10001;
const int WINDOWS_FONT_COUNT = 18;

struct WindowsFont
{
    HFONT m_font;
    int m_backgroundMode;
    COLORREF m_backgroundColor;
    COLORREF m_color;
};

bool IsWindowed(); // 0x00491440

extern HWND g_window;   // 0x0058b46c
extern int g_hasFront;  // 0x0058b498
extern int g_hasBack;   // 0x0058b49c
extern int g_hasBuffer; // 0x0058b4a0

// GLOBAL: SPEL 0x0050beb0
int g_windowsFont = -1;

// GLOBAL: SPEL 0x0050beb8
WindowsFont g_windowsFonts[WINDOWS_FONT_COUNT] = {
    {0, TRANSPARENT, RGB(255, 255, 255), RGB(0, 0, 0)},
    {0, TRANSPARENT, RGB(255, 255, 255), RGB(0, 0, 0)},
    {0, TRANSPARENT, RGB(255, 255, 255), RGB(0, 0, 0)},
    {0, TRANSPARENT, RGB(255, 255, 255), RGB(0, 0, 0)},
    {0, TRANSPARENT, RGB(255, 255, 255), RGB(0, 0, 0)},
    {0, TRANSPARENT, RGB(255, 255, 255), RGB(0, 0, 0)},
    {0, TRANSPARENT, RGB(255, 255, 255), RGB(0, 0, 0)},
    {0, TRANSPARENT, RGB(255, 255, 255), RGB(0, 0, 0)},
    {0, TRANSPARENT, RGB(255, 255, 255), RGB(0, 0, 0)},
    {0, TRANSPARENT, RGB(255, 255, 255), RGB(0, 0, 0)},
    {0, TRANSPARENT, RGB(255, 255, 255), RGB(0, 0, 0)},
    {0, TRANSPARENT, RGB(255, 255, 255), RGB(0, 0, 0)},
    {0, TRANSPARENT, RGB(255, 255, 255), RGB(0, 0, 0)},
    {0, TRANSPARENT, RGB(255, 255, 255), RGB(0, 0, 0)},
    {0, TRANSPARENT, RGB(255, 255, 255), RGB(0, 0, 0)},
    {0, TRANSPARENT, RGB(255, 255, 255), RGB(0, 0, 0)},
    {0, TRANSPARENT, RGB(255, 255, 255), RGB(0, 0, 0)},
    {0, TRANSPARENT, RGB(255, 255, 255), RGB(0, 0, 0)}};

// Always 0: nothing in the program sets it, or fills in the fonts above.
// GLOBAL: SPEL 0x00590434
int g_useWindowsFont = 0;

// The text starts at the left top of the window, also for the front screen of a program in a window.
// FUNCTION: SPEL 0x004938c0
int PrintText(int focus, int x, int y, const char* format, ...)
{
    HDC dc;
    SIZE size;
    POINT origin;
    RECT area;
    RECT client;
    char text[400];
    va_list arguments;
    if (IsWindowed() && focus == SCREEN_FRONT)
    {
        GetClientRect(g_window, &client);
        origin.x = client.left;
        origin.y = client.top;
        ClientToScreen(g_window, &origin);
        x += origin.x;
        y += origin.y;
    }
    va_start(arguments, format);
    vsprintf(text, format, arguments);
    va_end(arguments);
    switch (focus)
    {
    case SCREEN_FRONT:
        if (!g_hasFront)
            return ERROR_NO_SCREEN;
        RestoreSurface(g_frontSurface);
        if (g_frontSurface->GetDC(&dc) == DD_OK)
        {
            if (g_useWindowsFont)
            {
                SelectObject(dc, g_windowsFonts[g_windowsFont].m_font);
                SetTextColor(dc, g_windowsFonts[g_windowsFont].m_color);
                SetBkColor(dc, g_windowsFonts[g_windowsFont].m_backgroundColor);
                SetBkMode(dc, g_windowsFonts[g_windowsFont].m_backgroundMode);
                GetTextExtentPoint32(dc, text, lstrlen(text), &size);
                SetRect(&area, x, y, x + size.cx, y + size.cy);
                ExtTextOut(dc, x, y, 0, &area, text, lstrlen(text), 0);
            }
            else
            {
                SetBkColor(dc, RGB(0, 0, 255));
                SetTextColor(dc, RGB(255, 255, 0));
                TextOut(dc, x, y, text, lstrlen(text));
            }
            g_frontSurface->ReleaseDC(dc);
        }
        break;
    case SCREEN_BACK:
        if (!g_hasBack)
            return ERROR_NO_SCREEN;
        RestoreSurface(g_backSurface);
        if (g_backSurface->GetDC(&dc) == DD_OK)
        {
            if (g_useWindowsFont)
            {
                SelectObject(dc, g_windowsFonts[g_windowsFont].m_font);
                SetTextColor(dc, g_windowsFonts[g_windowsFont].m_color);
                SetBkColor(dc, g_windowsFonts[g_windowsFont].m_backgroundColor);
                SetBkMode(dc, g_windowsFonts[g_windowsFont].m_backgroundMode);
                GetTextExtentPoint32(dc, text, lstrlen(text), &size);
                SetRect(&area, x, y, x + size.cx, y + size.cy);
                ExtTextOut(dc, x, y, 0, &area, text, lstrlen(text), 0);
            }
            else
            {
                SetBkColor(dc, RGB(0, 0, 255));
                SetTextColor(dc, RGB(255, 255, 0));
                TextOut(dc, x, y, text, lstrlen(text));
            }
            g_backSurface->ReleaseDC(dc);
        }
        break;
    case SCREEN_BUFFER:
        if (!g_hasBuffer)
            return ERROR_NO_SCREEN;
        RestoreSurface(g_bufferScreen);
        if (g_bufferScreen->GetDC(&dc) == DD_OK)
        {
            if (g_useWindowsFont)
            {
                SelectObject(dc, g_windowsFonts[g_windowsFont].m_font);
                SetTextColor(dc, g_windowsFonts[g_windowsFont].m_color);
                SetBkColor(dc, g_windowsFonts[g_windowsFont].m_backgroundColor);
                SetBkMode(dc, g_windowsFonts[g_windowsFont].m_backgroundMode);
                GetTextExtentPoint32(dc, text, lstrlen(text), &size);
                SetRect(&area, x, y, x + size.cx, y + size.cy);
                ExtTextOut(dc, x, y, 0, &area, text, lstrlen(text), 0);
            }
            else
            {
                SetBkColor(dc, RGB(0, 0, 255));
                SetTextColor(dc, RGB(255, 255, 0));
                TextOut(dc, x, y, text, lstrlen(text));
            }
            g_bufferScreen->ReleaseDC(dc);
        }
        break;
    default:
        FatalError(" %s(%d) : unidentified focus error.\n", SOURCE, 259);
        break;
    }
    return 0;
}
