// Messages, errors and the screen modes. Original file: Initlib.cpp of Davilex's dxdraw library. The
// functions before 0x4916b0 lie between Light.cpp and it. The names are ours.
#include "initlib.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <windows.h>

#include <ddraw.h>

#include "clipblit.h"
#include "pformat.h"
#include "surface.h"

#define SOURCE "C:\\libraries\\dxdraw\\Initlib.cpp"

enum Variable
{
    VARIABLE_DISPLAY_MODE,
    VARIABLE_FLAGS,
    VARIABLE_DRIVER
};

struct Driver; // in hwinfo.cpp; it starts with its GUID

int FreeAllImages();                   // 0x00499d70
int StopTimers();                      // 0x0049bc80
void ReleaseInput();                   // 0x0049bd40
void ReleaseUnk0x0059acb4();           // 0x0049bdc0
int HandleMessageOrMouse();            // 0x0049ae80
void ReadPixelFormat();                // 0x004972c0
int InitPalette();                     // 0x00493dd0
int FindDrivers();                     // 0x0049a970
Driver* ChooseDriver(int choice);      // 0x0049a990
int FindDisplayModes();                // 0x0049aaf0
int IsDisplayModeAvailable(int index); // 0x0049ab50
int GetSystemInformation();            // 0x0049a430
// 0x0049aed0
LRESULT CALLBACK HandleWindowMessage(HWND window, UINT message, WPARAM wParam, LPARAM lParam);

// GLOBAL: SPEL 0x0050a9c4
int g_displayMode = 3;

// GLOBAL: SPEL 0x0050a9c8
int g_screenWidth = 640;

// GLOBAL: SPEL 0x0050a9cc
int g_screenHeight = 480;

// GLOBAL: SPEL 0x0050a9d0
int g_screenBits = 8;

// GLOBAL: SPEL 0x0050a9d4
int g_cooperativeLevel = DDSCL_EXCLUSIVE | DDSCL_FULLSCREEN;

// GLOBAL: SPEL 0x0050a9d8
int g_canFlip = 1;

// Which driver the program asks ChooseDriver (hwinfo.cpp) for.
// GLOBAL: SPEL 0x0050a9dc
int g_driverChoice = 1;

// The modes the program knows. m_isAvailable is set when the driver has the mode.
// GLOBAL: SPEL 0x0050a9e0
DisplayMode g_displayModes[DISPLAY_MODE_COUNT] = {
    {320, 200, 8, 1, 0},
    {320, 240, 8, 1, 0},
    {640, 400, 8, 0, 0},
    {640, 480, 8, 0, 0},
    {800, 600, 8, 0, 0},
    {1024, 768, 8, 0, 0},
    {320, 200, 16, 1, 0},
    {320, 240, 16, 1, 0},
    {640, 400, 16, 0, 0},
    {640, 480, 16, 0, 0},
    {800, 600, 16, 0, 0},
    {1024, 768, 16, 0, 0},
    {1280, 1024, 16, 0, 0},
    {1600, 1200, 16, 0, 0},
    {320, 200, 24, 1, 0},
    {320, 240, 24, 1, 0},
    {640, 400, 24, 0, 0},
    {640, 480, 24, 0, 0},
    {800, 600, 24, 0, 0},
    {1024, 768, 24, 0, 0}};

// The number of the color that is not drawn.
// GLOBAL: SPEL 0x0050ab70
int g_transparentIndex = 255;

// The number of bytes from one line of the front screen to the next, and those of the others.
// GLOBAL: SPEL 0x0058b3f4
int g_frontPitch = 0;

// GLOBAL: SPEL 0x0058b408
IDirectDrawSurface2* g_frontSurface2 = 0;

// GLOBAL: SPEL 0x0058b454
IDirectDraw* g_directDraw = 0;

// GLOBAL: SPEL 0x0058b458
IDirectDrawSurface* g_bufferScreen = 0;

// GLOBAL: SPEL 0x0058b45c
IDirectDraw2* g_directDraw2 = 0;

// GLOBAL: SPEL 0x0058b460
int g_backPitch = 0;

// GLOBAL: SPEL 0x0058b464
IDirectDrawSurface2* g_bufferSurface2 = 0;

// GLOBAL: SPEL 0x0058b46c
HWND g_window = 0;

// GLOBAL: SPEL 0x0058b470
int g_bufferPitch = 0;

// GLOBAL: SPEL 0x0058b474
IDirectDrawSurface* g_frontSurface = 0;

// GLOBAL: SPEL 0x0058b478
IDirectDrawSurface* g_backSurface = 0;

// GLOBAL: SPEL 0x0058b480
IDirectDrawSurface2* g_backSurface2 = 0;

// GLOBAL: SPEL 0x0058b484
int g_canLockFront = 0;

// GLOBAL: SPEL 0x0058b488
int g_canLockBack = 0;

// GLOBAL: SPEL 0x0058b48c
int g_canLockBuffer = 0;

// GLOBAL: SPEL 0x0058b490
int g_hasWindow = 0;

// GLOBAL: SPEL 0x0058b494
int g_directDrawIsMade = 0;

// GLOBAL: SPEL 0x0058b498
int g_hasFront = 0;

// GLOBAL: SPEL 0x0058b49c
int g_hasBack = 0;

// GLOBAL: SPEL 0x0058b4a0
int g_hasBuffer = 0;

// GLOBAL: SPEL 0x0058b4a4
int g_isCooperative = 0;

// m_cannotLockFront of the display mode.
// GLOBAL: SPEL 0x0058b4a8
int g_cannotLockFront = 0;

// GLOBAL: SPEL 0x0058b4ac
bool g_isWindowed = false;

// GLOBAL: SPEL 0x0058b4b0
int g_logEnabled = 0;

// 0 for debug.txt, 1 for the debugger.
// GLOBAL: SPEL 0x0058b4b4
int g_logTarget = 0;

// GLOBAL: SPEL 0x0058b4b8
int g_transparentColor = 0;

// GLOBAL: SPEL 0x0058b4bc
int g_convertColors = 0;

// FUNCTION: SPEL 0x00491430
void SetWindowed(bool isWindowed)
{
    g_isWindowed = isWindowed;
}

// FUNCTION: SPEL 0x00491440
bool IsWindowed()
{
    return g_isWindowed;
}

int HandleMessages(); // 0x0049ae00

// FUNCTION: SPEL 0x00491450
void SetLog(int target, int enabled)
{
    g_logEnabled = enabled;
    g_logTarget = target;
}

// Writes a line to the log. For the debugger it sends the buffer without filling it.
// FUNCTION: SPEL 0x00491470
void Log(const char* format, ...)
{
    char text[1024];
    if (g_logEnabled == 1)
    {
        switch (g_logTarget)
        {
        case 0:
        {
            FILE* file = fopen("debug.txt", "at+");
            if (file)
            {
                va_list args;
                va_start(args, format);
                text[1023] = 0;
                _vsnprintf(text, 1023, format, args);
                fprintf(file, text);
                fclose(file);
            }
            break;
        }
        case 1:
            OutputDebugString(text);
            break;
        }
    }
}

// FUNCTION: SPEL 0x00491500
void SetTransparentColor(int color)
{
    g_transparentColor = color;
}

// Releases everything and closes the window.
// FUNCTION: SPEL 0x00491510
void CloseDirectDraw()
{
    ReleaseUnk0x0059acb4();
    FreeAllImages();
    if (g_directDrawIsMade)
    {
        ReleaseInput();
        if (g_hasFront)
        {
            Log("Releasing screen\n");
            g_frontSurface->Release();
            g_frontSurface = 0;
            g_hasFront = 0;
        }
        if (g_hasBack && !g_canFlip)
        {
            Log("Releasing buffer screen\n");
            g_backSurface->Release();
            g_backSurface = 0;
            g_hasBack = 0;
        }
        if (g_hasBuffer)
        {
            Log("Releasing buffer screen\n");
            g_bufferScreen->Release();
            g_bufferScreen = 0;
            g_hasBuffer = 0;
        }
        Log("Releasing dd object\n");
        g_directDraw->Release();
        g_directDraw = 0;
        g_directDrawIsMade = 0;
    }
    StopTimers();
    Log("post quit\n");
    PostMessage(g_window, WM_CLOSE, 0, 0);
    while (HandleMessageOrMouse())
        ;
}

// Shows the message and stops the program.
// FUNCTION: SPEL 0x00491620
void FatalError(const char* format, ...)
{
    char text[400];
    va_list args;
    va_start(args, format);
    vsprintf(text, format, args);
    SetLog(0, 1);
    Log("[%d] %s\n", 0, text);
    ShowWindow(g_window, SW_MINIMIZE);
    while (HandleMessages())
        ;
    MessageBoxEx(0, text, "Fout", MB_ICONERROR | MB_SETFOREGROUND, 0);
    ExitProcess(1);
    CloseDirectDraw();
    exit(0);
}

// Shows the back screen: with a flip, or with a copy in a window.
// FUNCTION: SPEL 0x004916b0
void ShowBackScreen()
{
    POINT origin;
    RECT window;
    RECT source;
    HRESULT result;
    if (IsWindowed())
    {
        GetClientRect(g_window, &window);
        origin.x = window.left;
        origin.y = window.top;
        ClientToScreen(g_window, &origin);
    }
    else
    {
        origin.x = 0;
        origin.y = 0;
    }
    window.left = origin.x;
    window.top = origin.y;
    window.right += origin.x;
    window.bottom += origin.y;
    source.left = 0;
    source.top = 0;
    source.right = g_screenWidth;
    source.bottom = g_screenHeight;
    if (g_canFlip)
    {
        RestoreSurface(g_frontSurface);
        RestoreSurface(g_backSurface);
        result = g_frontSurface->Flip(0, DDFLIP_WAIT);
        if (result != DD_OK)
            FatalError(" %s(%d) : error flipping surfaces\n", SOURCE, 1332, GetDirectDrawError(result));
    }
    else
    {
        RestoreSurface(g_frontSurface);
        RestoreSurface(g_backSurface);
        result = g_frontSurface->Blt(&window, g_backSurface, &source, DDBLT_WAIT, 0);
        if (result != DD_OK)
            FatalError(" %s(%d) : blitting error (%s).", SOURCE, 1343, GetDirectDrawError(result));
    }
}

// With add = 1 the flags are added to those that are there.
// FUNCTION: SPEL 0x00491800
int SetVariable(int variable, int value, int add)
{
    switch (variable)
    {
    case VARIABLE_DISPLAY_MODE:
        // One too far: the last mode has number DISPLAY_MODE_COUNT - 1.
        if (value < 0 || value > DISPLAY_MODE_COUNT)
            FatalError(" %s(%d) : error predefined screen mode variable is out of bounds", SOURCE, 1398);
        g_displayMode = value;
        g_screenWidth = g_displayModes[value].m_width;
        g_screenHeight = g_displayModes[value].m_height;
        g_screenBits = g_displayModes[value].m_bits;
        g_cannotLockFront = g_displayModes[value].m_cannotLockFront;
        break;
    case VARIABLE_FLAGS:
        if (add == 1)
            g_cooperativeLevel |= value;
        else
            g_cooperativeLevel = value;
        break;
    case VARIABLE_DRIVER:
        g_driverChoice = value;
        break;
    default:
        FatalError(" %s(%d) : unknown variable (%d) requested", SOURCE, 1417, variable);
        break;
    }
    return 0;
}

// FUNCTION: SPEL 0x004918d0
const char* GetDirectDrawError(int error)
{
    switch (error)
    {
    case DDERR_GENERIC:
        return "undefined error condition";
    case DDERR_UNSUPPORTED:
        return "operation is not supported";
    case DDERR_OUTOFMEMORY:
        return "application out of free memory";
    case DDERR_INVALIDPARAMS:
        return "one or more invalid parameters";
    case DDERR_INCOMPATIBLEPRIMARY:
        return "primary surface creation request is incompatible with existing primary surface";
    case DDERR_INVALIDCAPS:
        return "one or more of the capability bits are incorrect";
    case DDERR_INVALIDMODE:
        return "screen mode not supported";
    case DDERR_INVALIDOBJECT:
        return "pointer is not a dd object";
    case DDERR_INVALIDPIXELFORMAT:
        return "pixel format is invalid";
    case DDERR_LOCKEDSURFACES:
        return "one or more surfaces of the dd object are locked";
    case DDERR_NOT8BITCOLOR:
        return "surface does not use an 8 bit palette, while the requested operation does";
    case DDERR_NOALPHAHW:
        return "hardware does not support alpha acceleration";
    case DDERR_NOCOOPERATIVELEVELSET:
        return "the setcooperativelevel must be called before attempting to create anything";
    case DDERR_NOEXCLUSIVEMODE:
        return "exclusive mode necessary for this operation";
    case DDERR_NOFLIPHW:
        return "(hardware) flipping of visible surfaces is not supported";
    case DDERR_NOZBUFFERHW:
        return "(hardware) no hardware support for zbuffering is present";
    case DDERR_OUTOFCAPS:
        return "hardware needed for this operation has already been allocated";
    case DDERR_OUTOFVIDEOMEMORY:
        return "application out of video memory";
    case DDERR_SURFACEBUSY:
        return "access to surface denied by other thread";
    case DDERR_DIRECTDRAWALREADYCREATED:
        return "direct draw object already created";
    case DDERR_EXCLUSIVEMODEALREADYSET:
        return "exclusive mode was already set";
    case DDERR_HWNDALREADYSET:
        return "cooperative level for HWND already set. It cannot be reset while the process has surfaces or palettes created";
    case DDERR_HWNDSUBCLASSED:
        return "dd is prevented from restoring state because of subclassing the HWND dd cooperative level";
    case DDERR_IMPLICITLYCREATED:
        return "this surface was implicitly created, therefore restore is impossible";
    case DDERR_INVALIDDIRECTDRAWGUID:
        return "direct draw invalid gui id";
    case DDERR_INVALIDSURFACETYPE:
        return "surface type incompatible with operation";
    case DDERR_NODIRECTDRAWHW:
        return "hardware only dd objects not allowed; driver does not support any hardware";
    case DDERR_NOEMULATION:
        return "there is no software emulation for the requested function";
    case DDERR_NOMIPMAPHW:
        return "(hardware) no mipmap texture mapping hardware is present";
    case DDERR_NOPALETTEATTACHED:
        return "there was no palette attached to the surface";
    case DDERR_NOPALETTEHW:
        return "there is no hardware support for 16- or 256 color palettes";
    case DDERR_NOTPALETTIZED:
        return "the surface being used is not a palette based surface";
    case DDERR_PRIMARYSURFACEALREADYEXISTS:
        return "application already created a primary surface";
    case DDERR_SURFACELOST:
        return "access to surface denied because memory is gone";
    case DDERR_UNSUPPORTEDMODE:
        return "display is currently in an unsuppported mode";
    case DDERR_WASSTILLDRAWING:
        return "previous blit is still in progress";
    case DDERR_WRONGMODE:
        return "surface was created in different mode";
    default:
        return "unidentified error";
    }
}

// FUNCTION: SPEL 0x00492220
void FillRectangle(int screen, int left, int top, int right, int bottom, int color)
{
    DDBLTFX effects;
    RECT area;
    HRESULT result;
    area.left = left;
    area.right = right;
    area.top = top;
    area.bottom = bottom;
    effects.dwSize = sizeof(effects);
    if (g_screenBits == 16 || g_screenBits == 24)
    {
        if (g_convertColors)
            effects.dwFillColor = ConvertColor(color, 24);
        else
            effects.dwFillColor = color;
    }
    else
        effects.dwFillColor = color;
    switch (screen)
    {
    case SCREEN_FRONT:
        RestoreSurface(g_frontSurface);
        result = g_frontSurface->Blt(&area, 0, 0, DDBLT_COLORFILL | DDBLT_WAIT, &effects);
        if (result != DD_OK)
            FatalError(" %s(%d) : blitting error (%s).", SOURCE, 1696, GetDirectDrawError(result));
        break;
    case SCREEN_BUFFER:
        RestoreSurface(g_bufferScreen);
        result = g_bufferScreen->Blt(&area, 0, 0, DDBLT_COLORFILL | DDBLT_WAIT, &effects);
        if (result != DD_OK)
            FatalError(" %s(%d) : blitting error (%s).", SOURCE, 1705, GetDirectDrawError(result));
        break;
    case SCREEN_BACK:
        RestoreSurface(g_backSurface);
        result = g_backSurface->Blt(&area, 0, 0, DDBLT_COLORFILL | DDBLT_WAIT, &effects);
        if (result != DD_OK)
            FatalError(" %s(%d) : blitting error (%s).", SOURCE, 1714, GetDirectDrawError(result));
        break;
    }
}

// FUNCTION: SPEL 0x00492390
void ClearScreen(int screen, int color)
{
    FillRectangle(screen, 0, 0, g_screenWidth, g_screenHeight, color);
}

// Makes the front, the back and the third screen, as far as they are not there.
// FUNCTION: SPEL 0x004923c0
void CreateScreens()
{
    IDirectDrawClipper* clipper = 0;
    DDCOLORKEY key;
    DDSCAPS capabilities;
    DDSURFACEDESC description;
    HRESULT result;
    key.dwColorSpaceLowValue = key.dwColorSpaceHighValue = g_transparentIndex;
    if (IsWindowed())
        g_canFlip = 0;
    if (!g_hasFront)
    {
        // Once more without flipping when the screen cannot be locked.
        for (;;)
        {
            memset(&description, 0, sizeof(description));
            description.dwSize = sizeof(description);
            if (g_canFlip)
            {
                description.dwFlags = DDSD_CAPS | DDSD_BACKBUFFERCOUNT;
                description.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE | DDSCAPS_FLIP | DDSCAPS_COMPLEX | DDSCAPS_3DDEVICE;
            }
            else
            {
                description.dwFlags = DDSD_CAPS;
                description.ddsCaps.dwCaps = DDSCAPS_PRIMARYSURFACE | DDSCAPS_3DDEVICE;
            }
            description.dwBackBufferCount = g_canFlip;
            Log("creating\n");
            result = g_directDraw->CreateSurface(&description, &g_frontSurface, 0);
            if (result != DD_OK)
                FatalError(" %s(%d) : could not create primary surface (%s).", SOURCE, 1813, GetDirectDrawError(result));
            result = g_frontSurface->QueryInterface(IID_IDirectDrawSurface2, (void**)&g_frontSurface2);
            if (result != DD_OK)
                FatalError(" %s(%d) : could not create dd2 surface for screen\n", SOURCE, 1816, GetDirectDrawError(result));
            Log("locking\n");
            if (CanLockScreen(SCREEN_FRONT))
            {
                g_canLockFront = 1;
                void* pixels = LockSurface(g_frontSurface, &g_frontPitch);
                Log("locking inter\n");
                UnlockSurface(g_frontSurface, pixels);
                Log("locking done\n");
                break;
            }
            if (!g_canFlip || g_cannotLockFront)
                break;
            g_frontSurface->Release();
            g_frontSurface2->Release();
            g_canFlip = 0;
        }
        Log("getting pixel format\n");
        ReadPixelFormat();
        if (g_pixelFormat != PIXEL_FORMAT_NONE)
        {
            if (g_pixelFormat != PIXEL_FORMAT_24_TO_16)
                key.dwColorSpaceLowValue = key.dwColorSpaceHighValue = ConvertColor(g_transparentIndex, 8);
            else
                key.dwColorSpaceLowValue = key.dwColorSpaceHighValue = ConvertColor(g_transparentColor, 24);
        }
        else
            key.dwColorSpaceLowValue = key.dwColorSpaceHighValue = g_transparentIndex;
        result = g_frontSurface->SetColorKey(DDCKEY_SRCBLT, &key);
        if (result != DD_OK)
            FatalError(" %s(%d) : failed to set color key(%s)\n", SOURCE, 1867, GetDirectDrawError(result));
        g_hasFront = 1;
    }
    if (!g_hasBack)
    {
        if (g_canFlip)
        {
            Log("back screen 1\n");
            capabilities.dwCaps = DDSCAPS_BACKBUFFER;
            result = g_frontSurface->GetAttachedSurface(&capabilities, &g_backSurface);
            if (result != DD_OK)
                FatalError(" %s(%d) : unable to create attached surface (%s).", SOURCE, 1880, GetDirectDrawError(result));
            result = g_backSurface->QueryInterface(IID_IDirectDrawSurface2, (void**)&g_backSurface2);
            if (result != DD_OK)
                FatalError(" %s(%d) : unable to create attached surface (%s).", SOURCE, 1884, GetDirectDrawError(result));
            Log("back screen locking 1\n");
            if (CanLockScreen(SCREEN_BACK))
            {
                g_canLockBack = 1;
                void* pixels = LockSurface(g_backSurface, &g_backPitch);
                UnlockSurface(g_backSurface, pixels);
                Log("back screen locking done1\n");
            }
        }
        else
        {
            Log("back screen2\n");
            g_backSurface =
                CreateSurface(g_screenWidth, g_screenHeight,
                              (IsWindowed() ? DDSCAPS_VIDEOMEMORY : DDSCAPS_SYSTEMMEMORY) | DDSCAPS_3DDEVICE);
            result = g_backSurface->QueryInterface(IID_IDirectDrawSurface2, (void**)&g_backSurface2);
            if (result != DD_OK)
                FatalError(" %s(%d) : unable to create attached surface (%s).", SOURCE, 1908, GetDirectDrawError(result));
            if (CanLockScreen(SCREEN_BACK))
            {
                g_canLockBack = 1;
                void* pixels = LockSurface(g_backSurface, &g_backPitch);
                UnlockSurface(g_backSurface, pixels);
                Log("back screen locking done2\n");
            }
        }
        if (g_pixelFormat != PIXEL_FORMAT_NONE)
        {
            if (g_pixelFormat != PIXEL_FORMAT_24_TO_16)
                key.dwColorSpaceLowValue = key.dwColorSpaceHighValue = ConvertColor(g_transparentIndex, 8);
            else
                key.dwColorSpaceLowValue = key.dwColorSpaceHighValue = ConvertColor(g_transparentColor, 24);
        }
        else
            key.dwColorSpaceLowValue = key.dwColorSpaceHighValue = g_transparentIndex;
        result = g_backSurface->SetColorKey(DDCKEY_SRCBLT, &key);
        if (result != DD_OK)
            FatalError(" %s(%d) : failed to set color key(%s)\n", SOURCE, 1947, GetDirectDrawError(result));
        g_hasBack = 1;
    }
    if (!g_hasBuffer)
    {
        g_bufferScreen = CreateSurface(g_screenWidth, g_screenHeight, DDSCAPS_SYSTEMMEMORY | DDSCAPS_3DDEVICE);
        result = g_bufferScreen->QueryInterface(IID_IDirectDrawSurface2, (void**)&g_bufferSurface2);
        if (result != DD_OK)
            FatalError(" %s(%d) : query interface for surface 1 ptr (%s).", SOURCE, 1956, GetDirectDrawError(result));
        if (CanLockScreen(SCREEN_BUFFER))
        {
            g_canLockBuffer = 1;
            void* pixels = LockSurface(g_bufferScreen, &g_bufferPitch);
            UnlockSurface(g_bufferScreen, pixels);
        }
        if (g_pixelFormat != PIXEL_FORMAT_NONE)
        {
            if (g_pixelFormat != PIXEL_FORMAT_24_TO_16)
                key.dwColorSpaceLowValue = key.dwColorSpaceHighValue = ConvertColor(g_transparentIndex, 8);
            else
                key.dwColorSpaceLowValue = key.dwColorSpaceHighValue = ConvertColor(g_transparentColor, 24);
        }
        else
            key.dwColorSpaceLowValue = key.dwColorSpaceHighValue = g_transparentIndex;
        result = g_bufferScreen->SetColorKey(DDCKEY_SRCBLT, &key);
        if (result != DD_OK)
            FatalError(" %s(%d) : failed to set color key(%s)\n", SOURCE, 1993, GetDirectDrawError(result));
        g_hasBuffer = 1;
    }
    if (IsWindowed())
    {
        result = DirectDrawCreateClipper(0, &clipper, 0);
        if (result != DD_OK)
            FatalError(" %s(%d) : failed create Clipper object (%s)\n", SOURCE, 2005, GetDirectDrawError(result));
        result = clipper->SetHWnd(0, g_window);
        if (result != DD_OK)
            FatalError(" %s(%d) : failed set Clipper HWND (%s)\n", SOURCE, 2012, GetDirectDrawError(result));
        result = g_frontSurface->SetClipper(clipper);
        if (result != DD_OK)
            FatalError(" %s(%d) : failed set Prim surf Clipper (%s)\n", SOURCE, 2019, GetDirectDrawError(result));
        clipper->Release();
    }
    Log("init palette done\n");
    InitPalette();
    ClearScreen(SCREEN_BUFFER, 0);
    ClearScreen(SCREEN_BACK, 0);
    ShowBackScreen();
}

// Makes the window, and starts DirectDraw in the chosen mode.
// FUNCTION: SPEL 0x004929e0
int InitDirectDraw(HINSTANCE instance, int show, const char* className, const char* title)
{
    time_t now;
    time(&now);
    srand(now);
    if (!g_hasWindow)
    {
        WNDCLASS windowClass;
        windowClass.style = CS_HREDRAW | CS_VREDRAW;
        windowClass.lpfnWndProc = HandleWindowMessage;
        windowClass.cbClsExtra = 0;
        windowClass.cbWndExtra = 0;
        windowClass.hInstance = instance;
        windowClass.hIcon = LoadIcon(instance, IDI_APPLICATION);
        windowClass.hCursor = LoadCursor(0, IDC_ARROW);
        windowClass.hbrBackground = 0;
        windowClass.lpszMenuName = 0;
        windowClass.lpszClassName = className;
        RegisterClass(&windowClass);
        int width;
        int height;
        DWORD extendedStyle;
        DWORD style;
        if (IsWindowed())
        {
            width = g_screenWidth;
            height = g_screenHeight;
            extendedStyle = WS_EX_OVERLAPPEDWINDOW;
            style = WS_CAPTION;
            g_cooperativeLevel = DDSCL_NORMAL;
        }
        else
        {
            extendedStyle = WS_EX_APPWINDOW;
            style = WS_POPUP;
            width = GetSystemMetrics(SM_CXSCREEN);
            height = GetSystemMetrics(SM_CYSCREEN);
        }
        Log("*** init xvgalib *** : version %s\n", "Mar 15 2000");
        g_window = CreateWindowEx(extendedStyle, className, title, style, 0, 0, width, height, 0, 0, instance, 0);
        if (!g_window)
        {
            Log("failure to make window\n");
            return 0;
        }
        // The inside of the window gets the size of the screen.
        RECT area;
        GetClientRect(g_window, &area);
        MoveWindow(g_window, area.left, area.top, width + (width - (area.right - area.left)),
                   height + (height - (area.bottom - area.top)), TRUE);
        Log("window defined\n");
        ShowWindow(g_window, show);
        UpdateWindow(g_window);
        g_hasWindow = 1;
    }
    HRESULT result;
    Log("starting direct draw driver search\n");
    FindDrivers();
    Log("Finished search\n");
    if (!g_directDrawIsMade)
    {
        Log("create direct draw object\n");
        Driver* driver = ChooseDriver(g_driverChoice);
        result = DirectDrawCreate((GUID*)driver, &g_directDraw, 0);
        if (result != DD_OK)
            FatalError(" %s(%d) : could not create dd object (%s).", SOURCE, 2193, GetDirectDrawError(result));
        g_directDrawIsMade = 1;
    }
    if (!g_isCooperative)
    {
        Log("set cooperative level\n");
        result = g_directDraw->SetCooperativeLevel(g_window, g_cooperativeLevel);
        if (result != DD_OK)
            FatalError(" %s(%d) : could not set cooperative level (%s).", SOURCE, 2203, GetDirectDrawError(result));
        g_isCooperative = 1;
    }
    result = g_directDraw->QueryInterface(IID_IDirectDraw2, (void**)&g_directDraw2);
    if (result != DD_OK)
        FatalError(" %s(%d) : could not query interface dd object (%s).", SOURCE, 2209, GetDirectDrawError(result));
    FindDisplayModes();
    if (!IsDisplayModeAvailable(g_displayMode))
        Log("could not find mode\n");
    Log("set display mode %dx%dx%d\n", g_screenWidth, g_screenHeight, g_screenBits);
    if (!IsWindowed())
    {
        result = g_directDraw2->SetDisplayMode(g_screenWidth, g_screenHeight, g_screenBits, 0, 0);
        if (result != DD_OK)
            FatalError(" %s(%d) : could not set display mode (%s).", SOURCE, 2225, GetDirectDrawError(result));
    }
    SetClipLimits(0, 0, g_screenWidth, g_screenHeight);
    CreateScreens();
    Log("init input\n");
    Log("system info\n");
    GetSystemInformation();
    return 1;
}
