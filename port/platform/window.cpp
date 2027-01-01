// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
// The window and its messages. There is one window, always in front, and nothing on the screen yet.
#include <chrono>
#include <deque>
#include <stdio.h>
#include <windows.h>

#include "port.h"

static const HWND THE_WINDOW = (HWND) 1;

static WNDPROC g_handler;
static std::deque<MSG>& g_messages = *new std::deque<MSG>; // never deleted, like the folders in files.cpp
static LONG g_windowWidth;
static LONG g_windowHeight;
static int g_frameLimit;
static int g_frameCount;

void PortSetFrameLimit(int count)
{
    g_frameLimit = count;
}

void PortCountFrame()
{
    g_frameCount++;
    if (g_frameLimit && g_frameCount >= g_frameLimit)
        PostQuitMessage(0);
}

long long PortGetMicroseconds()
{
    static const auto start = std::chrono::steady_clock::now();
    return std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start).count();
}

DWORD GetTickCount()
{
    return PortGetMicroseconds() / 1000;
}

DWORD timeGetTime()
{
    return GetTickCount();
}

BOOL QueryPerformanceCounter(LARGE_INTEGER* count)
{
    count->QuadPart = PortGetMicroseconds();
    return TRUE;
}

BOOL QueryPerformanceFrequency(LARGE_INTEGER* frequency)
{
    frequency->QuadPart = 1000000;
    return TRUE;
}

ATOM RegisterClass(const WNDCLASS* windowClass)
{
    g_handler = windowClass->lpfnWndProc;
    return 1;
}

HWND CreateWindowEx(DWORD, LPCSTR, LPCSTR, DWORD, int, int, int width, int height, HWND, HMENU, HINSTANCE, LPVOID)
{
    g_windowWidth = width;
    g_windowHeight = height;
    return THE_WINDOW;
}

BOOL ShowWindow(HWND window, int command)
{
    if (command != SW_MINIMIZE)
    {
        g_handler(window, WM_ACTIVATEAPP, TRUE, 0);
        g_handler(window, WM_ACTIVATE, 1, 0);
        g_handler(window, WM_SETFOCUS, 0, 0);
    }
    return TRUE;
}

BOOL MoveWindow(HWND, int, int, int width, int height, BOOL)
{
    g_windowWidth = width;
    g_windowHeight = height;
    return TRUE;
}

BOOL GetClientRect(HWND, RECT* area)
{
    return SetRect(area, 0, 0, g_windowWidth, g_windowHeight);
}

BOOL SetRect(RECT* area, int left, int top, int right, int bottom)
{
    *area = {left, top, right, bottom};
    return TRUE;
}

BOOL PostMessage(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
    MSG posted = {};
    posted.hwnd = window;
    posted.message = message;
    posted.wParam = wParam;
    posted.lParam = lParam;
    posted.time = GetTickCount();
    g_messages.push_back(posted);
    return TRUE;
}

void PostQuitMessage(int code)
{
    PostMessage(NULL, WM_QUIT, code, 0);
}

BOOL PeekMessage(MSG* message, HWND, UINT, UINT, UINT)
{
    if (g_messages.empty())
        return FALSE;
    *message = g_messages.front();
    g_messages.pop_front();
    return TRUE;
}

LRESULT DispatchMessage(const MSG* message)
{
    return message->hwnd && g_handler ? g_handler(message->hwnd, message->message, message->wParam, message->lParam) : 0;
}

LRESULT DefWindowProc(HWND window, UINT message, WPARAM, LPARAM)
{
    if (message == WM_CLOSE)
        g_handler(window, WM_DESTROY, 0, 0);
    return 0;
}

BOOL TranslateMessage(const MSG*)
{
    return FALSE;
}

BOOL WaitMessage()
{
    return TRUE;
}

BOOL UpdateWindow(HWND)
{
    return TRUE;
}

BOOL GetUpdateRect(HWND, RECT*, BOOL)
{
    return FALSE;
}

HDC BeginPaint(HWND, PAINTSTRUCT* paint)
{
    *paint = {};
    return NULL;
}

BOOL EndPaint(HWND, const PAINTSTRUCT*)
{
    return TRUE;
}

BOOL ClientToScreen(HWND, POINT*)
{
    return TRUE;
}

BOOL ScreenToClient(HWND, POINT*)
{
    return TRUE;
}

BOOL GetCursorPos(POINT* point)
{
    *point = {0, 0};
    return TRUE;
}

HCURSOR SetCursor(HCURSOR)
{
    return NULL;
}

HCURSOR LoadCursor(HINSTANCE, LPCSTR)
{
    return NULL;
}

HICON LoadIcon(HINSTANCE, LPCSTR)
{
    return NULL;
}

short GetAsyncKeyState(int)
{
    return 0;
}

BOOL KillTimer(HWND, UINT)
{
    return TRUE;
}

BOOL MessageBeep(UINT)
{
    return TRUE;
}

int MessageBox(HWND, LPCSTR text, LPCSTR title, UINT)
{
    fprintf(stderr, "%s: %s\n", title, text);
    return 1;
}

int MessageBoxEx(HWND window, LPCSTR text, LPCSTR title, UINT type, WORD)
{
    return MessageBox(window, text, title, type);
}

// Text that Windows draws. Surface::GetDC gives nothing to draw on, so the game doesn't get here.
BOOL DeleteObject(HGDIOBJ)
{
    return TRUE;
}

HGDIOBJ SelectObject(HDC, HGDIOBJ)
{
    return NULL;
}

COLORREF SetBkColor(HDC, COLORREF)
{
    return 0;
}

int SetBkMode(HDC, int)
{
    return OPAQUE;
}

COLORREF SetTextColor(HDC, COLORREF)
{
    return 0;
}

BOOL ExtTextOut(HDC, int, int, UINT, const RECT*, LPCSTR, UINT, const int*)
{
    return FALSE;
}

BOOL GetTextExtentPoint32(HDC, LPCSTR, int, SIZE* size)
{
    *size = {0, 0};
    return FALSE;
}

BOOL TextOut(HDC, int, int, LPCSTR, int)
{
    return FALSE;
}
