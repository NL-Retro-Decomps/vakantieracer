// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 The Grachten Racer decomp contributors
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
// From the port of Grachten Racer (https://github.com/NL-Retro-Decomps/grachtenracer), changed for this game.
#ifndef PORT_WINDOWS_H
#define PORT_WINDOWS_H

// The part of Windows that the game's code uses, for systems without <windows.h>. The port uses it on
// Windows too, so that it is the same everywhere. The numbers are those of Windows.

#include <math.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef int BOOL;
typedef unsigned char BYTE;
typedef unsigned short WORD;
typedef uint32_t DWORD;
typedef int32_t LONG;
typedef unsigned int UINT;
typedef int32_t HRESULT;
typedef DWORD* LPDWORD;
typedef DWORD COLORREF;
typedef void* LPVOID;
typedef const char* LPCTSTR;
typedef UINT WPARAM;
typedef LONG LPARAM;
typedef LONG LRESULT;
typedef LPCTSTR LPCSTR;
typedef char* LPSTR;
typedef WORD ATOM;

typedef struct HWND__* HWND;
typedef struct HDC__* HDC;
typedef struct HBRUSH__* HBRUSH;
typedef struct HCURSOR__* HCURSOR;
typedef struct HFONT__* HFONT;
typedef struct HICON__* HICON;
typedef struct HINSTANCE__* HINSTANCE;
typedef struct HMENU__* HMENU;
typedef void* HGDIOBJ;
typedef void* HANDLE;
typedef void* HLOCAL;

#define TRUE 1
#define FALSE 0

// On Windows the compiler and SDL have their own for these.
#undef __stdcall
#undef __fastcall
#undef __cdecl
#define __stdcall
#define __fastcall
#define __cdecl
#undef WINAPI
#define WINAPI
#define CALLBACK

#define S_OK 0
#define E_NOTIMPL ((HRESULT) 0x80004001u)
#define E_NOINTERFACE ((HRESULT) 0x80004002u)
#define E_FAIL ((HRESULT) 0x80004005u)
#define E_OUTOFMEMORY ((HRESULT) 0x8007000eu)
#define E_INVALIDARG ((HRESULT) 0x80070057u)
#define FAILED(result) ((HRESULT) (result) < 0)

struct GUID
{
    DWORD Data1;
    WORD Data2;
    WORD Data3;
    BYTE Data4[8];
};
inline bool operator==(const GUID& a, const GUID& b) { return !memcmp(&a, &b, sizeof(GUID)); }
inline bool operator!=(const GUID& a, const GUID& b) { return !(a == b); }

struct IUnknown
{
    virtual HRESULT QueryInterface(const GUID& id, void** object) = 0;
    virtual DWORD AddRef() = 0;
    virtual DWORD Release() = 0;
};

struct RECT
{
    LONG left;
    LONG top;
    LONG right;
    LONG bottom;
};

struct POINT
{
    LONG x;
    LONG y;
};

struct SIZE
{
    LONG cx;
    LONG cy;
};

struct PALETTEENTRY
{
    BYTE peRed;
    BYTE peGreen;
    BYTE peBlue;
    BYTE peFlags;
};

// The headers of a .bmp file.
#pragma pack(push, 2)
struct BITMAPFILEHEADER
{
    WORD bfType;
    DWORD bfSize;
    WORD bfReserved1;
    WORD bfReserved2;
    DWORD bfOffBits;
};
#pragma pack(pop)

struct BITMAPINFOHEADER
{
    DWORD biSize;
    LONG biWidth;
    LONG biHeight;
    WORD biPlanes;
    WORD biBitCount;
    DWORD biCompression;
    DWORD biSizeImage;
    LONG biXPelsPerMeter;
    LONG biYPelsPerMeter;
    DWORD biClrUsed;
    DWORD biClrImportant;
};
#define BI_RGB 0

union LARGE_INTEGER
{
    struct
    {
        DWORD LowPart;
        LONG HighPart;
    };
    int64_t QuadPart;
};

#define HIWORD(value) ((WORD) ((DWORD) (value) >> 16))
#define LOWORD(value) ((WORD) (value))

// The window and its messages.

typedef LRESULT(CALLBACK* WNDPROC)(HWND window, UINT message, WPARAM wParam, LPARAM lParam);

struct WNDCLASS
{
    UINT style;
    WNDPROC lpfnWndProc;
    int cbClsExtra;
    int cbWndExtra;
    HINSTANCE hInstance;
    HICON hIcon;
    HCURSOR hCursor;
    HBRUSH hbrBackground;
    LPCSTR lpszMenuName;
    LPCSTR lpszClassName;
};

typedef struct tagMSG
{
    HWND hwnd;
    UINT message;
    WPARAM wParam;
    LPARAM lParam;
    DWORD time;
    POINT pt;
} MSG;

#define WM_ACTIVATE 0x0006
#define WM_DESTROY 0x0002
#define WM_SETFOCUS 0x0007
#define WM_KILLFOCUS 0x0008
#define WM_PAINT 0x000f
#define WM_CLOSE 0x0010
#define WM_QUIT 0x0012
#define WM_ERASEBKGND 0x0014
#define WM_ACTIVATEAPP 0x001c
#define WM_SETCURSOR 0x0020
#define WM_DRAWITEM 0x002b
#define WM_MEASUREITEM 0x002c
#define WM_KEYDOWN 0x0100
#define WM_CHAR 0x0102
#define WM_SYSKEYDOWN 0x0104
#define WM_SYSCHAR 0x0106
#define WM_COMMAND 0x0111
#define WM_TIMER 0x0113
#define WM_INITMENU 0x0116
#define WM_MENUSELECT 0x011f
#define WM_CTLCOLORMSGBOX 0x0132
#define WM_CTLCOLOREDIT 0x0133
#define WM_CTLCOLORLISTBOX 0x0134
#define WM_CTLCOLORBTN 0x0135
#define WM_CTLCOLORDLG 0x0136
#define WM_CTLCOLORSCROLLBAR 0x0137
#define WM_CTLCOLORSTATIC 0x0138
#define WM_MOUSEMOVE 0x0200
#define WM_LBUTTONDOWN 0x0201
#define WM_LBUTTONUP 0x0202
#define WM_RBUTTONDOWN 0x0204
#define WM_RBUTTONUP 0x0205
#define WM_DEVICECHANGE 0x0219
#define WM_QUERYNEWPALETTE 0x030f
#define WM_PALETTECHANGED 0x0311

#define CS_VREDRAW 0x1
#define CS_HREDRAW 0x2
#define IDC_ARROW ((LPCSTR) 32512)
#define IDI_APPLICATION ((LPCSTR) 32512)
#define MB_OK 0x0
#define MB_ICONHAND 0x10
#define MB_ICONERROR MB_ICONHAND
#define MB_SETFOREGROUND 0x10000
#define PM_REMOVE 0x1
#define SM_CXSCREEN 0
#define SM_CYSCREEN 1
#define SM_MOUSEPRESENT 19
#define SM_NETWORK 63
#define SM_CLEANBOOT 67
#define SM_SLOWMACHINE 73
#define SW_MINIMIZE 6
#define WS_CAPTION 0xc00000
#define WS_POPUP 0x80000000
#define WS_EX_OVERLAPPEDWINDOW 0x300
#define WS_EX_APPWINDOW 0x40000

#define DRIVE_UNKNOWN 0
#define DRIVE_NO_ROOT_DIR 1
#define DRIVE_REMOVABLE 2
#define DRIVE_FIXED 3
#define DRIVE_REMOTE 4
#define DRIVE_CDROM 5
#define DRIVE_RAMDISK 6

// The numbers Windows gives the keys.
#define VK_LBUTTON 0x01
#define VK_RBUTTON 0x02
#define VK_BACK 0x08
#define VK_TAB 0x09
#define VK_RETURN 0x0d
#define VK_SHIFT 0x10
#define VK_CONTROL 0x11
#define VK_MENU 0x12
#define VK_PAUSE 0x13
#define VK_CAPITAL 0x14
#define VK_ESCAPE 0x1b
#define VK_SPACE 0x20
#define VK_PRIOR 0x21
#define VK_NEXT 0x22
#define VK_END 0x23
#define VK_HOME 0x24
#define VK_LEFT 0x25
#define VK_UP 0x26
#define VK_RIGHT 0x27
#define VK_DOWN 0x28
#define VK_SNAPSHOT 0x2c
#define VK_INSERT 0x2d
#define VK_DELETE 0x2e
#define VK_LWIN 0x5b
#define VK_RWIN 0x5c
#define VK_APPS 0x5d
#define VK_NUMPAD0 0x60
#define VK_NUMPAD1 0x61
#define VK_NUMPAD2 0x62
#define VK_NUMPAD3 0x63
#define VK_NUMPAD4 0x64
#define VK_NUMPAD5 0x65
#define VK_NUMPAD6 0x66
#define VK_NUMPAD7 0x67
#define VK_NUMPAD8 0x68
#define VK_NUMPAD9 0x69
#define VK_MULTIPLY 0x6a
#define VK_ADD 0x6b
#define VK_SEPARATOR 0x6c
#define VK_SUBTRACT 0x6d
#define VK_DECIMAL 0x6e
#define VK_DIVIDE 0x6f
#define VK_F1 0x70
#define VK_F2 0x71
#define VK_F3 0x72
#define VK_F4 0x73
#define VK_F5 0x74
#define VK_F6 0x75
#define VK_F7 0x76
#define VK_F8 0x77
#define VK_F9 0x78
#define VK_F10 0x79
#define VK_F11 0x7a
#define VK_F12 0x7b
#define VK_F13 0x7c
#define VK_F14 0x7d
#define VK_F15 0x7e
#define VK_NUMLOCK 0x90
#define VK_SCROLL 0x91
#define VK_RSHIFT 0xa1

// The computer, the clock and the memory.

struct SYSTEM_INFO
{
    DWORD dwNumberOfProcessors;
    DWORD dwProcessorType;
};
#define PROCESSOR_INTEL_386 386
#define PROCESSOR_INTEL_486 486
#define PROCESSOR_INTEL_PENTIUM 586

struct MEMORYSTATUS
{
    DWORD dwLength;
    DWORD dwMemoryLoad;
    DWORD dwTotalPhys;
    DWORD dwAvailPhys;
    DWORD dwTotalPageFile;
    DWORD dwAvailPageFile;
    DWORD dwTotalVirtual;
    DWORD dwAvailVirtual;
};

#define LMEM_MOVEABLE 0x2
#define LMEM_ZEROINIT 0x40
#define LPTR LMEM_ZEROINIT

void ExitProcess(UINT code);
BOOL GetComputerName(LPSTR name, DWORD* size);
BOOL GetUserName(LPSTR name, DWORD* size);
UINT GetDriveType(LPCSTR root);
void GetSystemInfo(SYSTEM_INFO* info);
int GetSystemMetrics(int index);
DWORD GetTickCount();
DWORD timeGetTime();
void GlobalMemoryStatus(MEMORYSTATUS* status);
HLOCAL LocalAlloc(UINT flags, UINT size);
HLOCAL LocalFree(HLOCAL memory);
HLOCAL LocalReAlloc(HLOCAL memory, UINT size, UINT flags);
void OutputDebugString(LPCSTR text);
BOOL QueryPerformanceCounter(LARGE_INTEGER* count);
BOOL QueryPerformanceFrequency(LARGE_INTEGER* frequency);

// The settings files.

UINT GetPrivateProfileIntA(LPCSTR section, LPCSTR key, int value, LPCSTR path);
DWORD GetPrivateProfileStringA(LPCSTR section, LPCSTR key, LPCSTR value, LPSTR text, DWORD size, LPCSTR path);
BOOL WritePrivateProfileStringA(LPCSTR section, LPCSTR key, LPCSTR text, LPCSTR path);

// The window, the mouse and the keyboard.

struct DRAWITEMSTRUCT
{
    HWND hwndItem;
};

struct PAINTSTRUCT
{
    HDC hdc;
    RECT rcPaint;
};

HDC BeginPaint(HWND window, PAINTSTRUCT* paint);
BOOL ClientToScreen(HWND window, POINT* point);
HWND CreateWindowEx(DWORD extendedStyle, LPCSTR className, LPCSTR title, DWORD style, int x, int y, int width,
                    int height, HWND parent, HMENU menu, HINSTANCE instance, LPVOID data);
LRESULT DefWindowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam);
LRESULT DispatchMessage(const MSG* message);
BOOL EndPaint(HWND window, const PAINTSTRUCT* paint);
short GetAsyncKeyState(int key);
BOOL GetClientRect(HWND window, RECT* area);
BOOL GetCursorPos(POINT* point);
BOOL GetUpdateRect(HWND window, RECT* area, BOOL erase);
BOOL KillTimer(HWND window, UINT timer);
HCURSOR LoadCursor(HINSTANCE instance, LPCSTR name);
HICON LoadIcon(HINSTANCE instance, LPCSTR name);
BOOL MessageBeep(UINT type);
int MessageBox(HWND window, LPCSTR text, LPCSTR title, UINT type);
int MessageBoxEx(HWND window, LPCSTR text, LPCSTR title, UINT type, WORD language);
BOOL MoveWindow(HWND window, int x, int y, int width, int height, BOOL repaint);
BOOL PeekMessage(MSG* message, HWND window, UINT first, UINT last, UINT flags);
BOOL PostMessage(HWND window, UINT message, WPARAM wParam, LPARAM lParam);
void PostQuitMessage(int code);
ATOM RegisterClass(const WNDCLASS* windowClass);
BOOL ScreenToClient(HWND window, POINT* point);
HCURSOR SetCursor(HCURSOR cursor);
BOOL SetRect(RECT* area, int left, int top, int right, int bottom);
BOOL ShowWindow(HWND window, int command);
BOOL TranslateMessage(const MSG* message);
BOOL UpdateWindow(HWND window);
BOOL WaitMessage();

// Drawing with Windows itself (GDI).

#define RGB(red, green, blue) ((COLORREF) ((BYTE) (red) | (WORD) ((BYTE) (green) << 8) | (DWORD) (BYTE) (blue) << 16))
#define GetRValue(color) ((BYTE) (color))
#define GetGValue(color) ((BYTE) ((WORD) (color) >> 8))
#define GetBValue(color) ((BYTE) ((color) >> 16))
#define TRANSPARENT 1
#define OPAQUE 2

BOOL DeleteObject(HGDIOBJ object);
HGDIOBJ SelectObject(HDC dc, HGDIOBJ object);
COLORREF SetBkColor(HDC dc, COLORREF color);
int SetBkMode(HDC dc, int mode);
COLORREF SetTextColor(HDC dc, COLORREF color);
BOOL ExtTextOut(HDC dc, int x, int y, UINT options, const RECT* area, LPCSTR text, UINT length, const int* widths);
BOOL GetTextExtentPoint32(HDC dc, LPCSTR text, int length, SIZE* size);
inline int lstrlen(LPCSTR text) { return strlen(text); }
BOOL TextOut(HDC dc, int x, int y, LPCSTR text, int length);

// Microsoft's names in the C library.

#undef __max
#undef __min
#define __max(a, b) ((a) > (b) ? (a) : (b))
#define __min(a, b) ((a) < (b) ? (a) : (b))

int _access(const char* path, int mode);
char* _getcwd(char* path, int size);
int wsprintf(LPSTR text, LPCSTR format, ...);
#define _strcmpi _stricmp
#define strcmpi _stricmp
#define stricmp _stricmp
#ifndef _WIN32
char* _itoa(int value, char* text, int base);
void _makepath(char* path, const char* drive, const char* folder, const char* name, const char* extension);
int _snprintf(char* text, size_t size, const char* format, ...);
void _splitpath(const char* path, char* drive, char* folder, char* name, char* extension);
int _stricmp(const char* a, const char* b);
int _strnicmp(const char* a, const char* b, size_t count);
char* _strupr(char* text);
int _vsnprintf(char* text, size_t size, const char* format, va_list arguments);
#endif

#endif
