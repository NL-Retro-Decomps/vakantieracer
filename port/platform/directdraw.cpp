// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
// DirectDraw: pictures in memory and on the graphics card.
#include <ddraw.h>
#include <utility>

#include "port.h"
#include "surface.h"

PORT_GUID IID_IDirectDraw2 = {0xb3a6f3e0, 0x2b43, 0x11cf, {0xa2, 0xde, 0x00, 0xaa, 0x00, 0xb9, 0x33, 0x56}};
PORT_GUID IID_IDirectDrawSurface2 = {0x57805885, 0x6eec, 0x11cf, {0x94, 0x41, 0xa8, 0x23, 0x03, 0xc1, 0x0e, 0x27}};

IDirect3D2* PortCreateDirect3D();

// The mode of the screen. Surfaces that don't name a format have that of the screen: red, green and blue in 5, 6 and
// 5 bits.
static DWORD g_width = 640;
static DWORD g_height = 480;
static const DDPIXELFORMAT g_format = {sizeof(DDPIXELFORMAT), DDPF_RGB, 0, {16}, 0xf800, 0x07e0, 0x001f, {0}};

static int BytesPerPixel(const DDSURFACEDESC& description)
{
    return (description.ddpfPixelFormat.dwRGBBitCount + 7) / 8;
}

Surface::Surface(const DDSURFACEDESC& description)
    : m_description(description), m_colorKey(), m_hasColorKey(false), m_target(NULL), m_isTargetOld(true),
      m_isMemoryOld(false), m_renderTexture(NULL), m_back(NULL), m_depth(NULL), m_texture(this)
{
    bool isScreen = description.ddsCaps.dwCaps & DDSCAPS_PRIMARYSURFACE;
    if (isScreen)
    {
        m_description.dwWidth = g_width;
        m_description.dwHeight = g_height;
    }
    if (description.ddsCaps.dwCaps & DDSCAPS_ZBUFFER)
    {
        m_description.ddpfPixelFormat = {};
        m_description.ddpfPixelFormat.dwRGBBitCount = description.dwZBufferBitDepth;
    }
    else if (!(description.dwFlags & DDSD_PIXELFORMAT))
        m_description.ddpfPixelFormat = g_format;
    m_description.dwFlags |= DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT;
    m_description.lPitch = (m_description.dwWidth * BytesPerPixel(m_description) + 3) & ~3;
    m_description.lpSurface = NULL;
    m_pixels.resize(m_description.lPitch * m_description.dwHeight);
    if (isScreen && description.dwFlags & DDSD_BACKBUFFERCOUNT && description.dwBackBufferCount)
    {
        DDSURFACEDESC back = m_description;
        back.dwFlags &= ~DDSD_BACKBUFFERCOUNT;
        back.ddsCaps.dwCaps = (back.ddsCaps.dwCaps & ~DDSCAPS_PRIMARYSURFACE) | DDSCAPS_BACKBUFFER;
        m_back = new Surface(back);
    }
}

Surface::~Surface()
{
    PortDeleteTarget(m_target);
    PortDeleteTexture(m_renderTexture);
    if (m_back)
        m_back->Release();
    if (m_depth)
        m_depth->Release();
}

// One color of a pixel, as 0 to 255.
static BYTE GetColor(DWORD pixel, DWORD mask)
{
    if (!mask)
        return 255;
    DWORD lowest = mask & -mask;
    DWORD most = mask / lowest;
    return ((unsigned long long) ((pixel & mask) / lowest) * 255 + most / 2) / most;
}

static DWORD MakeColor(BYTE color, DWORD mask)
{
    if (!mask)
        return 0;
    DWORD lowest = mask & -mask;
    DWORD most = mask / lowest;
    return (DWORD) (((unsigned long long) color * most + 127) / 255) * lowest;
}

static std::vector<BYTE> ToCard(const DDSURFACEDESC& description, const std::vector<BYTE>& pixels, const DWORD* key)
{
    const DDPIXELFORMAT& format = description.ddpfPixelFormat;
    int size = BytesPerPixel(description);
    std::vector<BYTE> result(description.dwWidth * description.dwHeight * 4);
    BYTE* to = result.data();
    for (DWORD y = 0; y < description.dwHeight; y++)
    {
        for (DWORD x = 0; x < description.dwWidth; x++, to += 4)
        {
            DWORD pixel = 0;
            memcpy(&pixel, &pixels[y * description.lPitch + x * size], size);
            to[0] = GetColor(pixel, format.dwRBitMask);
            to[1] = GetColor(pixel, format.dwGBitMask);
            to[2] = GetColor(pixel, format.dwBBitMask);
            to[3] = key && pixel == *key ? 0 : GetColor(pixel, format.dwRGBAlphaBitMask);
        }
    }
    return result;
}

RenderTarget* Surface::GetTarget()
{
    if (!PortHasRenderer())
        return NULL;
    if (!m_target)
        m_target = PortCreateTarget(m_description.dwWidth, m_description.dwHeight);
    if (m_isTargetOld)
        PortWriteTarget(m_target, ToCard(m_description, m_pixels, NULL).data());
    m_isTargetOld = false;
    return m_target;
}

RenderTarget* Surface::GetTargetToDraw()
{
    RenderTarget* target = GetTarget();
    if (target)
        m_isMemoryOld = true;
    return target;
}

RenderTexture* Surface::GetRenderTexture()
{
    if (!m_renderTexture && PortHasRenderer())
    {
        UpdateMemory();
        const DWORD* key = m_hasColorKey ? &m_colorKey.dwColorSpaceLowValue : NULL;
        m_renderTexture = PortCreateTexture(m_description.dwWidth, m_description.dwHeight,
                                            ToCard(m_description, m_pixels, key).data(),
                                            m_description.ddpfPixelFormat.dwRGBAlphaBitMask, m_hasColorKey);
    }
    return m_renderTexture;
}

void Surface::UpdateMemory()
{
    if (!m_isMemoryOld)
        return;
    m_isMemoryOld = false;
    std::vector<BYTE> pixels(m_description.dwWidth * m_description.dwHeight * 4);
    if (!PortReadTarget(m_target, pixels.data()))
        return;
    const DDPIXELFORMAT& format = m_description.ddpfPixelFormat;
    int size = BytesPerPixel(m_description);
    const BYTE* from = pixels.data();
    for (DWORD y = 0; y < m_description.dwHeight; y++)
    {
        for (DWORD x = 0; x < m_description.dwWidth; x++, from += 4)
        {
            DWORD pixel = MakeColor(from[0], format.dwRBitMask) | MakeColor(from[1], format.dwGBitMask) |
                MakeColor(from[2], format.dwBBitMask);
            memcpy(&m_pixels[y * m_description.lPitch + x * size], &pixel, size);
        }
    }
}

void Surface::MarkMemoryChanged()
{
    m_isTargetOld = true;
    PortDeleteTexture(m_renderTexture);
    m_renderTexture = NULL;
}

// For a picture that is newer on the card than in memory: reading it back is slow.
bool Surface::CopyOnCard(Surface& source, const RECT& part, const RECT& area)
{
    if (!source.m_isMemoryOld || &source == this)
        return false;
    bool isWhole = !area.left && !area.top && area.right == (LONG) m_description.dwWidth &&
        area.bottom == (LONG) m_description.dwHeight;
    if (isWhole && m_target)
        m_isTargetOld = false; // all of it gets new pixels
    RenderTarget* target = GetTargetToDraw();
    if (!target)
        return false;
    PortCopyTarget(source.m_target, {part.left, part.top, part.right - part.left, part.bottom - part.top}, target,
                   {area.left, area.top, area.right - area.left, area.bottom - area.top});
    PortDeleteTexture(m_renderTexture);
    m_renderTexture = NULL;
    return true;
}

// The screen has a new picture.
void Surface::Show()
{
    RenderTarget* target = GetTarget();
    PortShowTarget(target);
    const char* screenshot = PortCountFrame();
    if (!screenshot)
        return;
    int width = m_description.dwWidth;
    int height = m_description.dwHeight;
    std::vector<BYTE> pixels;
    if (!target)
        pixels = ToCard(m_description, m_pixels, NULL);
    else if (!PortReadWholeTarget(target, width, height, pixels))
        return;
    PortSavePicture(screenshot, width, height, pixels.data());
}

HRESULT Surface::QueryInterface(const GUID& id, void** object)
{
    if (id == IID_IDirectDrawSurface2)
        *object = static_cast<IDirectDrawSurface2*>(this);
    else if (id == IID_IDirect3DTexture2)
        *object = static_cast<IDirect3DTexture2*>(&m_texture);
    else
        return Object::QueryInterface(id, object);
    AddRef();
    return DD_OK;
}

HRESULT Surface::AddAttachedSurface(IDirectDrawSurface* surface)
{
    surface->AddRef();
    if (m_depth)
        m_depth->Release();
    m_depth = surface;
    return DD_OK;
}

static bool GetArea(const RECT* wanted, const DDSURFACEDESC& description, RECT& area)
{
    area = {0, 0, (LONG) description.dwWidth, (LONG) description.dwHeight};
    if (!wanted)
        return true;
    bool isInside = wanted->left >= 0 && wanted->top >= 0 && wanted->right <= area.right &&
        wanted->bottom <= area.bottom && wanted->left < wanted->right && wanted->top < wanted->bottom;
    area = *wanted;
    return isInside;
}

HRESULT Surface::Blt(RECT* to, IDirectDrawSurface* source, RECT* from, DWORD flags, DDBLTFX* effects)
{
    RECT area;
    if (!GetArea(to, m_description, area))
        return DDERR_INVALIDPARAMS;
    int size = BytesPerPixel(m_description);
    int pitch = m_description.lPitch;
    if (flags & DDBLT_COLORFILL)
    {
        UpdateMemory();
        MarkMemoryChanged();
        for (int y = area.top; y < area.bottom; y++)
            for (int x = area.left; x < area.right; x++)
                memcpy(&m_pixels[y * pitch + x * size], &effects->dwFillColor, size);
        return DD_OK;
    }
    Surface* picture = static_cast<Surface*>(source);
    RECT part;
    if (!picture || !GetArea(from, picture->m_description, part))
        return DDERR_INVALIDPARAMS;
    if (BytesPerPixel(picture->m_description) != size)
        return DDERR_UNSUPPORTED;
    bool isScreen = m_description.ddsCaps.dwCaps & DDSCAPS_PRIMARYSURFACE;
    if (!(flags & DDBLT_KEYSRC) && CopyOnCard(*picture, part, area))
    {
        if (isScreen)
            Show();
        return DD_OK;
    }
    picture->UpdateMemory();
    UpdateMemory();
    MarkMemoryChanged();
    // From a copy when it is the same picture, so that the parts may overlap.
    std::vector<BYTE> copy;
    const BYTE* pixels = picture->m_pixels.data();
    if (picture == this)
    {
        copy = m_pixels;
        pixels = copy.data();
    }
    int width = area.right - area.left;
    int height = area.bottom - area.top;
    for (int y = 0; y < height; y++)
    {
        int fromY = part.top + y * (part.bottom - part.top) / height;
        for (int x = 0; x < width; x++)
        {
            int fromX = part.left + x * (part.right - part.left) / width;
            const BYTE* pixel = pixels + fromY * picture->m_description.lPitch + fromX * size;
            DWORD color = 0;
            memcpy(&color, pixel, size);
            if (flags & DDBLT_KEYSRC && color == picture->m_colorKey.dwColorSpaceLowValue)
                continue;
            memcpy(&m_pixels[(area.top + y) * pitch + (area.left + x) * size], pixel, size);
        }
    }
    if (isScreen)
        Show();
    return DD_OK;
}

HRESULT Surface::Flip(IDirectDrawSurface*, DWORD)
{
    if (!m_back)
        return DDERR_NOFLIPHW;
    m_pixels.swap(m_back->m_pixels);
    std::swap(m_target, m_back->m_target);
    std::swap(m_isTargetOld, m_back->m_isTargetOld);
    std::swap(m_isMemoryOld, m_back->m_isMemoryOld);
    std::swap(m_renderTexture, m_back->m_renderTexture);
    Show();
    return DD_OK;
}

HRESULT Surface::GetAttachedSurface(DDSCAPS* caps, IDirectDrawSurface** surface)
{
    if (!(caps->dwCaps & DDSCAPS_BACKBUFFER) || !m_back)
        return DDERR_INVALIDPARAMS;
    m_back->AddRef();
    *surface = m_back;
    return DD_OK;
}

// For the text that Windows draws. The game goes on without it.
HRESULT Surface::GetDC(HDC* dc)
{
    *dc = NULL;
    return DDERR_UNSUPPORTED;
}

HRESULT Surface::ReleaseDC(HDC)
{
    return DD_OK;
}

HRESULT Surface::GetPixelFormat(DDPIXELFORMAT* format)
{
    *format = m_description.ddpfPixelFormat;
    return DD_OK;
}

HRESULT Surface::GetSurfaceDesc(DDSURFACEDESC* description)
{
    *description = m_description;
    return DD_OK;
}

HRESULT Surface::IsLost()
{
    return DD_OK;
}

HRESULT Surface::Restore()
{
    return DD_OK;
}

HRESULT Surface::Lock(RECT* area, DDSURFACEDESC* description, DWORD, HANDLE)
{
    RECT part;
    if (!GetArea(area, m_description, part))
        return DDERR_INVALIDPARAMS;
    UpdateMemory();
    *description = m_description;
    description->lpSurface =
        m_pixels.data() + part.top * m_description.lPitch + part.left * BytesPerPixel(m_description);
    return DD_OK;
}

HRESULT Surface::Unlock(LPVOID)
{
    MarkMemoryChanged();
    return DD_OK;
}

HRESULT Surface::SetClipper(IDirectDrawClipper*)
{
    return DD_OK;
}

HRESULT Surface::SetColorKey(DWORD, DDCOLORKEY* key)
{
    m_colorKey = *key;
    m_hasColorKey = true;
    PortDeleteTexture(m_renderTexture);
    m_renderTexture = NULL;
    return DD_OK;
}

HRESULT Surface::SetPalette(IDirectDrawPalette*)
{
    return DD_OK;
}

bool Surface::CopyFrom(const Surface& source)
{
    if (source.m_pixels.size() != m_pixels.size() || source.m_description.lPitch != m_description.lPitch)
        return false;
    m_pixels = source.m_pixels;
    m_isMemoryOld = false;
    MarkMemoryChanged();
    return true;
}

class Palette : public Object<IDirectDrawPalette>
{
public:
    explicit Palette(const PALETTEENTRY* colors) { memcpy(m_colors, colors, sizeof(m_colors)); }
    HRESULT GetEntries(DWORD, DWORD first, DWORD count, PALETTEENTRY* colors) override
    {
        if (first > 256 || count > 256 - first)
            return DDERR_INVALIDPARAMS;
        memcpy(colors, m_colors + first, count * sizeof(PALETTEENTRY));
        return DD_OK;
    }
    HRESULT SetEntries(DWORD, DWORD first, DWORD count, PALETTEENTRY* colors) override
    {
        if (first > 256 || count > 256 - first)
            return DDERR_INVALIDPARAMS;
        memcpy(m_colors + first, colors, count * sizeof(PALETTEENTRY));
        return DD_OK;
    }

private:
    PALETTEENTRY m_colors[256];
};

class Clipper : public Object<IDirectDrawClipper>
{
public:
    HRESULT SetHWnd(DWORD, HWND) override { return DD_OK; }
};

class DirectDraw2 : public Object<IDirectDraw2>
{
public:
    HRESULT QueryInterface(const GUID& id, void** object) override
    {
        if (id != IID_IDirect3D2)
            return Object::QueryInterface(id, object);
        *object = PortCreateDirect3D();
        return DD_OK;
    }
    HRESULT SetDisplayMode(DWORD width, DWORD height, DWORD bits, DWORD, DWORD) override
    {
        if (bits != 16)
            return DDERR_INVALIDMODE;
        g_width = width;
        g_height = height;
        return DD_OK;
    }
    HRESULT WaitForVerticalBlank(DWORD, HANDLE) override { return DD_OK; }
};

class DirectDraw : public Object<IDirectDraw>
{
public:
    HRESULT QueryInterface(const GUID& id, void** object) override
    {
        if (id != IID_IDirectDraw2)
            return Object::QueryInterface(id, object);
        *object = static_cast<IDirectDraw2*>(new DirectDraw2);
        return DD_OK;
    }
    HRESULT CreatePalette(DWORD, PALETTEENTRY* colors, IDirectDrawPalette** palette, IUnknown*) override
    {
        *palette = new Palette(colors);
        return DD_OK;
    }
    HRESULT CreateSurface(DDSURFACEDESC* description, IDirectDrawSurface** surface, IUnknown*) override
    {
        *surface = new Surface(*description);
        return DD_OK;
    }
    HRESULT EnumDisplayModes(DWORD, DDSURFACEDESC*, LPVOID context, LPDDENUMMODESCALLBACK callback) override
    {
        static const int sizes[][2] = {{320, 200}, {640, 480}, {800, 600}, {1024, 768}, {1280, 1024}, {1600, 1200}};
        for (const int* size : sizes)
        {
            DDSURFACEDESC mode = {};
            mode.dwSize = sizeof(mode);
            mode.dwFlags = DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT;
            mode.dwWidth = size[0];
            mode.dwHeight = size[1];
            mode.ddpfPixelFormat = g_format;
            if (callback(&mode, context) != DDENUMRET_OK)
                break;
        }
        return DD_OK;
    }
    HRESULT SetCooperativeLevel(HWND, DWORD) override { return DD_OK; }
};

HRESULT DirectDrawCreate(GUID*, IDirectDraw** directDraw, IUnknown*)
{
    *directDraw = new DirectDraw;
    return DD_OK;
}

HRESULT DirectDrawCreateClipper(DWORD, IDirectDrawClipper** clipper, IUnknown*)
{
    *clipper = new Clipper;
    return DD_OK;
}

HRESULT DirectDrawEnumerate(LPDDENUMCALLBACK callback, LPVOID context)
{
    char description[] = "DirectDraw HAL";
    char name[] = "display";
    callback(NULL, description, name, context);
    return DD_OK;
}
