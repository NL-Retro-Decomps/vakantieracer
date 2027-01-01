// The surfaces of DirectDraw: pictures in memory, and the screens. Original file:
// C:\libraries\dxdraw\surface.cpp. The names are ours.
#include "surface.h"

#include <string.h>

#include "initlib.h"

#define SOURCE "C:\\libraries\\dxdraw\\surface.cpp"

// Gives the pixels of the surface.
// FUNCTION: SPEL 0x00491c70
void* LockSurface(IDirectDrawSurface* surface)
{
    DDSURFACEDESC description;
    memset(&description, 0, sizeof(description));
    description.dwSize = sizeof(description);
    RestoreSurface(surface);
    HRESULT result = surface->Lock(0, &description, DDLOCK_WAIT, 0);
    if (result != DD_OK)
        FatalError(" %s(%d) : could not lock surface (%s)\n", SOURCE, 33, GetDirectDrawError(result));
    return description.lpSurface;
}

// Gives the pixels of a screen, or 0 when it cannot be locked.
// FUNCTION: SPEL 0x00491ce0
void* LockScreen(int screen)
{
    DDSURFACEDESC description;
    IDirectDrawSurface* surface;
    switch (screen)
    {
    case SCREEN_FRONT:
        if (!g_canLockFront)
            return 0;
        surface = g_frontSurface;
        break;
    case SCREEN_BACK:
        if (!g_canLockBack)
            return 0;
        surface = g_backSurface;
        break;
    case SCREEN_BUFFER:
        if (!g_canLockBuffer)
            return 0;
        surface = g_bufferScreen;
        break;
    default:
        FatalError(" %s(%d) : unidentified focus error (%d).\n", SOURCE, 125, screen);
        break;
    }
    RestoreSurface(surface);
    memset(&description, 0, sizeof(description));
    description.dwSize = sizeof(description);
    HRESULT result = surface->Lock(0, &description, DDLOCK_WAIT, 0);
    if (result != DD_OK)
        FatalError(" %s(%d) : could not lock surface (%s)\n", SOURCE, 136, GetDirectDrawError(result));
    return description.lpSurface;
}

// Gives the length of a line as well.
// FUNCTION: SPEL 0x00491dc0
void* LockSurface(IDirectDrawSurface* surface, int* pitch)
{
    DDSURFACEDESC description;
    memset(&description, 0, sizeof(description));
    description.dwSize = sizeof(description);
    RestoreSurface(surface);
    HRESULT result = surface->Lock(0, &description, DDLOCK_WAIT, 0);
    if (result != DD_OK)
        FatalError(" %s(%d) : could not lock surface (%s)\n", SOURCE, 256, GetDirectDrawError(result));
    *pitch = description.lPitch;
    return description.lpSurface;
}

// FUNCTION: SPEL 0x00491e50
void UnlockScreen(int screen, void* pixels)
{
    IDirectDrawSurface* surface;
    switch (screen)
    {
    case SCREEN_FRONT:
        if (!g_canLockFront)
            return;
        surface = g_frontSurface;
        break;
    case SCREEN_BACK:
        if (!g_canLockBack)
            return;
        surface = g_backSurface;
        break;
    case SCREEN_BUFFER:
        if (!g_canLockBuffer)
            return;
        surface = g_bufferScreen;
        break;
    default:
        FatalError(" %s(%d) : unidentified focus error (%d).\n", SOURCE, 345, screen);
        break;
    }
    RestoreSurface(surface);
    HRESULT result = surface->Unlock(pixels);
    if (result != DD_OK)
        FatalError(" %s(%d) : could not unlock surface (%s)\n", SOURCE, 353, GetDirectDrawError(result));
}

// FUNCTION: SPEL 0x00491ef0
void UnlockSurface(IDirectDrawSurface* surface, void* pixels)
{
    RestoreSurface(surface);
    HRESULT result = surface->Unlock(pixels);
    if (result != DD_OK)
        FatalError(" %s(%d) : could not unlock surface (%s)\n", SOURCE, 376, GetDirectDrawError(result));
}

// Windows can take the memory of a surface away.
// FUNCTION: SPEL 0x00491f30
void RestoreSurface(IDirectDrawSurface* surface)
{
    if (surface->IsLost() != DD_OK)
        surface->Restore();
}

// FUNCTION: SPEL 0x00491f50
IDirectDrawSurface* CreateSurface(int width, int height)
{
    DDSURFACEDESC description;
    IDirectDrawSurface* surface;
    memset(&description, 0, sizeof(description));
    description.dwSize = sizeof(description);
    description.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH;
    description.ddsCaps.dwCaps = DDSCAPS_SYSTEMMEMORY;
    description.dwWidth = width;
    description.dwHeight = height;
    HRESULT result = g_directDraw->CreateSurface(&description, &surface, 0);
    if (result != DD_OK)
        FatalError(" %s(%d) : could not create surface (%s)\n", SOURCE, 463, GetDirectDrawError(result));
    return surface;
}

// FUNCTION: SPEL 0x00491fd0
IDirectDrawSurface* CreateSurface(int width, int height, int capabilities)
{
    DDSURFACEDESC description;
    IDirectDrawSurface* surface;
    memset(&description, 0, sizeof(description));
    description.dwSize = sizeof(description);
    description.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH;
    description.ddsCaps.dwCaps = capabilities;
    description.dwWidth = width;
    description.dwHeight = height;
    HRESULT result = g_directDraw->CreateSurface(&description, &surface, 0);
    if (result != DD_OK)
        FatalError(" %s(%d) : could not create surface (%s)\n", SOURCE, 540, GetDirectDrawError(result));
    return surface;
}

// FUNCTION: SPEL 0x00492060
IDirectDrawSurface* CreateSurface(int width, int height, int capabilities, DDPIXELFORMAT* format)
{
    DDSURFACEDESC description;
    IDirectDrawSurface* surface;
    memset(&description, 0, sizeof(description));
    description.dwSize = sizeof(description);
    description.dwFlags = DDSD_CAPS | DDSD_HEIGHT | DDSD_WIDTH | DDSD_PIXELFORMAT;
    description.ddsCaps.dwCaps = capabilities;
    description.dwWidth = width;
    description.dwHeight = height;
    description.ddpfPixelFormat = *format;
    HRESULT result = g_directDraw->CreateSurface(&description, &surface, 0);
    if (result != DD_OK)
        FatalError(" %s(%d) : could not create surface (%s)\n", SOURCE, 833, GetDirectDrawError(result));
    return surface;
}

// FUNCTION: SPEL 0x00492100
int CanLockScreen(int screen)
{
    DDSURFACEDESC description;
    IDirectDrawSurface* surface;
    if (g_cannotLockFront && screen == SCREEN_FRONT)
        return 0;
    switch (screen)
    {
    case SCREEN_FRONT:
        surface = g_frontSurface;
        break;
    case SCREEN_BACK:
        surface = g_backSurface;
        break;
    case SCREEN_BUFFER:
        surface = g_bufferScreen;
        break;
    default:
        FatalError(" %s(%d) : unidentified focus error (%d).\n", SOURCE, 1088, screen);
        break;
    }
    memset(&description, 0, sizeof(description));
    description.dwSize = sizeof(description);
    RestoreSurface(surface);
    if (surface->Lock(0, &description, DDLOCK_WAIT, 0) != DD_OK)
        return 0;
    return surface->Unlock(0) == DD_OK;
}

// FUNCTION: SPEL 0x004921c0
void ClearSurface(IDirectDrawSurface* surface, int color)
{
    DDBLTFX effects;
    effects.dwSize = sizeof(effects);
    effects.dwFillColor = color;
    RestoreSurface(surface);
    HRESULT result = surface->Blt(0, 0, 0, DDBLT_COLORFILL | DDBLT_WAIT, &effects);
    if (result != DD_OK)
        FatalError(" %s(%d) : clear surface blt error error (%s).", SOURCE, 1129, GetDirectDrawError(result));
}
