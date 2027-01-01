// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
#ifndef PORT_DDRAW_H
#define PORT_DDRAW_H

// The part of DirectDraw that the game uses. The port has its own classes behind these interfaces, so they only have
// the methods that the game calls. The numbers are those of Windows: the game writes some of them in its log.

#include <windows.h>

#define MAKE_DDHRESULT(code) ((HRESULT) (0x88760000u | (code)))

#define DD_OK 0
#define DDERR_GENERIC E_FAIL
#define DDERR_INCOMPATIBLEPRIMARY MAKE_DDHRESULT(95)
#define DDERR_INVALIDCAPS MAKE_DDHRESULT(100)
#define DDERR_INVALIDMODE MAKE_DDHRESULT(120)
#define DDERR_INVALIDOBJECT MAKE_DDHRESULT(130)
#define DDERR_INVALIDPARAMS E_INVALIDARG
#define DDERR_INVALIDPIXELFORMAT MAKE_DDHRESULT(145)
#define DDERR_LOCKEDSURFACES MAKE_DDHRESULT(160)
#define DDERR_NOALPHAHW MAKE_DDHRESULT(180)
#define DDERR_NOCOOPERATIVELEVELSET MAKE_DDHRESULT(212)
#define DDERR_NOEXCLUSIVEMODE MAKE_DDHRESULT(225)
#define DDERR_NOFLIPHW MAKE_DDHRESULT(230)
#define DDERR_NOT8BITCOLOR MAKE_DDHRESULT(320)
#define DDERR_NOZBUFFERHW MAKE_DDHRESULT(340)
#define DDERR_OUTOFCAPS MAKE_DDHRESULT(360)
#define DDERR_OUTOFMEMORY E_OUTOFMEMORY
#define DDERR_OUTOFVIDEOMEMORY MAKE_DDHRESULT(380)
#define DDERR_SURFACEBUSY MAKE_DDHRESULT(430)
#define DDERR_SURFACELOST MAKE_DDHRESULT(450)
#define DDERR_UNSUPPORTED E_NOTIMPL
#define DDERR_WASSTILLDRAWING MAKE_DDHRESULT(540)
#define DDERR_INVALIDDIRECTDRAWGUID MAKE_DDHRESULT(561)
#define DDERR_DIRECTDRAWALREADYCREATED MAKE_DDHRESULT(562)
#define DDERR_NODIRECTDRAWHW MAKE_DDHRESULT(563)
#define DDERR_PRIMARYSURFACEALREADYEXISTS MAKE_DDHRESULT(564)
#define DDERR_NOEMULATION MAKE_DDHRESULT(565)
#define DDERR_HWNDSUBCLASSED MAKE_DDHRESULT(570)
#define DDERR_HWNDALREADYSET MAKE_DDHRESULT(571)
#define DDERR_NOPALETTEATTACHED MAKE_DDHRESULT(572)
#define DDERR_NOPALETTEHW MAKE_DDHRESULT(573)
#define DDERR_EXCLUSIVEMODEALREADYSET MAKE_DDHRESULT(581)
#define DDERR_WRONGMODE MAKE_DDHRESULT(587)
#define DDERR_IMPLICITLYCREATED MAKE_DDHRESULT(588)
#define DDERR_NOTPALETTIZED MAKE_DDHRESULT(589)
#define DDERR_UNSUPPORTEDMODE MAKE_DDHRESULT(590)
#define DDERR_NOMIPMAPHW MAKE_DDHRESULT(591)
#define DDERR_INVALIDSURFACETYPE MAKE_DDHRESULT(592)

#define DDSCL_FULLSCREEN 0x1
#define DDSCL_NORMAL 0x8
#define DDSCL_EXCLUSIVE 0x10

#define DDSCAPS_BACKBUFFER 0x4
#define DDSCAPS_COMPLEX 0x8
#define DDSCAPS_FLIP 0x10
#define DDSCAPS_PRIMARYSURFACE 0x200
#define DDSCAPS_SYSTEMMEMORY 0x800
#define DDSCAPS_TEXTURE 0x1000
#define DDSCAPS_3DDEVICE 0x2000
#define DDSCAPS_VIDEOMEMORY 0x4000
#define DDSCAPS_ZBUFFER 0x20000
#define DDSCAPS_ALLOCONLOAD 0x4000000

#define DDSD_CAPS 0x1
#define DDSD_HEIGHT 0x2
#define DDSD_WIDTH 0x4
#define DDSD_BACKBUFFERCOUNT 0x20
#define DDSD_ZBUFFERBITDEPTH 0x40
#define DDSD_PIXELFORMAT 0x1000

#define DDPF_ALPHAPIXELS 0x1
#define DDPF_PALETTEINDEXED4 0x8
#define DDPF_PALETTEINDEXED8 0x20
#define DDPF_RGB 0x40

#define DDBD_32 0x100
#define DDBD_24 0x200
#define DDBD_16 0x400
#define DDBD_8 0x800

#define DDBLT_COLORFILL 0x400
#define DDBLT_KEYSRC 0x8000
#define DDBLT_WAIT 0x1000000
#define DDCKEY_SRCBLT 0x8
#define DDENUMRET_OK 1
#define DDFLIP_WAIT 0x1
#define DDLOCK_WAIT 0x1
#define DDPCAPS_8BIT 0x4
#define DDPCAPS_ALLOW256 0x40
#define DDWAITVB_BLOCKEND 0x4

struct DDCOLORKEY
{
    DWORD dwColorSpaceLowValue;
    DWORD dwColorSpaceHighValue;
};

struct DDPIXELFORMAT
{
    DWORD dwSize;
    DWORD dwFlags;
    DWORD dwFourCC;
    union
    {
        DWORD dwRGBBitCount;
        DWORD dwZBufferBitDepth;
        DWORD dwAlphaBitDepth;
    };
    DWORD dwRBitMask;
    DWORD dwGBitMask;
    DWORD dwBBitMask;
    union
    {
        DWORD dwRGBAlphaBitMask;
        DWORD dwRGBZBitMask;
    };
};

struct DDSCAPS
{
    DWORD dwCaps;
};

struct DDSURFACEDESC
{
    DWORD dwSize;
    DWORD dwFlags;
    DWORD dwHeight;
    DWORD dwWidth;
    union
    {
        LONG lPitch;
        DWORD dwLinearSize;
    };
    DWORD dwBackBufferCount;
    union
    {
        DWORD dwMipMapCount;
        DWORD dwZBufferBitDepth;
        DWORD dwRefreshRate;
    };
    DWORD dwAlphaBitDepth;
    DWORD dwReserved;
    LPVOID lpSurface;
    DDCOLORKEY ddckCKDestOverlay;
    DDCOLORKEY ddckCKDestBlt;
    DDCOLORKEY ddckCKSrcOverlay;
    DDCOLORKEY ddckCKSrcBlt;
    DDPIXELFORMAT ddpfPixelFormat;
    DDSCAPS ddsCaps;
};

// The game fills an area with a color and sets nothing else.
struct DDBLTFX
{
    DWORD dwSize;
    DWORD m_unused[19];
    union
    {
        DWORD dwFillColor;
        DWORD dwFillDepth;
    };
    DDCOLORKEY ddckDestColorkey;
    DDCOLORKEY ddckSrcColorkey;
};

struct IDirectDrawPalette : IUnknown
{
    virtual HRESULT GetEntries(DWORD flags, DWORD first, DWORD count, PALETTEENTRY* colors) = 0;
    virtual HRESULT SetEntries(DWORD flags, DWORD first, DWORD count, PALETTEENTRY* colors) = 0;
};

struct IDirectDrawClipper : IUnknown
{
    virtual HRESULT SetHWnd(DWORD flags, HWND window) = 0;
};

struct IDirectDrawSurface : IUnknown
{
    virtual HRESULT AddAttachedSurface(IDirectDrawSurface* surface) = 0;
    virtual HRESULT Blt(RECT* to, IDirectDrawSurface* source, RECT* from, DWORD flags, DDBLTFX* effects) = 0;
    virtual HRESULT Flip(IDirectDrawSurface* target, DWORD flags) = 0;
    virtual HRESULT GetAttachedSurface(DDSCAPS* caps, IDirectDrawSurface** surface) = 0;
    virtual HRESULT GetDC(HDC* dc) = 0;
    virtual HRESULT GetPixelFormat(DDPIXELFORMAT* format) = 0;
    virtual HRESULT GetSurfaceDesc(DDSURFACEDESC* description) = 0;
    virtual HRESULT IsLost() = 0;
    virtual HRESULT Lock(RECT* area, DDSURFACEDESC* description, DWORD flags, HANDLE event) = 0;
    virtual HRESULT ReleaseDC(HDC dc) = 0;
    virtual HRESULT Restore() = 0;
    virtual HRESULT SetClipper(IDirectDrawClipper* clipper) = 0;
    virtual HRESULT SetColorKey(DWORD flags, DDCOLORKEY* key) = 0;
    virtual HRESULT SetPalette(IDirectDrawPalette* palette) = 0;
    virtual HRESULT Unlock(LPVOID pixels) = 0;
};
typedef IDirectDrawSurface* LPDIRECTDRAWSURFACE;

struct IDirectDrawSurface2 : IDirectDrawSurface
{
};

typedef HRESULT(CALLBACK* LPDDENUMMODESCALLBACK)(DDSURFACEDESC* mode, LPVOID context);
typedef BOOL(CALLBACK* LPDDENUMCALLBACK)(GUID* guid, LPSTR description, LPSTR name, LPVOID context);

struct IDirectDraw : IUnknown
{
    virtual HRESULT CreatePalette(DWORD flags, PALETTEENTRY* colors, IDirectDrawPalette** palette, IUnknown* outer) = 0;
    virtual HRESULT CreateSurface(DDSURFACEDESC* description, IDirectDrawSurface** surface, IUnknown* outer) = 0;
    virtual HRESULT EnumDisplayModes(DWORD flags, DDSURFACEDESC* like, LPVOID context, LPDDENUMMODESCALLBACK callback) = 0;
    virtual HRESULT SetCooperativeLevel(HWND window, DWORD flags) = 0;
};

struct IDirectDraw2 : IUnknown
{
    virtual HRESULT SetDisplayMode(DWORD width, DWORD height, DWORD bits, DWORD rate, DWORD flags) = 0;
    virtual HRESULT WaitForVerticalBlank(DWORD flags, HANDLE event) = 0;
};

extern const GUID IID_IDirectDraw2;
extern const GUID IID_IDirectDrawSurface2;

HRESULT DirectDrawCreate(GUID* guid, IDirectDraw** directDraw, IUnknown* outer);
HRESULT DirectDrawCreateClipper(DWORD flags, IDirectDrawClipper** clipper, IUnknown* outer);
HRESULT DirectDrawEnumerate(LPDDENUMCALLBACK callback, LPVOID context);

#endif
