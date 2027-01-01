// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
// Direct3D: it takes everything and draws nothing yet.
#include <d3d.h>

#include "surface.h"

const GUID IID_IDirect3D2 = {0x6aae1ec1, 0x662a, 0x11d0, {0x88, 0x9d, 0x00, 0xaa, 0x00, 0xbb, 0xb7, 0x6a}};
const GUID IID_IDirect3DTexture2 = {0x93281502, 0x8cf8, 0x11d0, {0x89, 0xab, 0x00, 0xa0, 0xc9, 0x05, 0x41, 0x29}};
const GUID IID_IDirect3DHALDevice = {0x84e63de0, 0x46aa, 0x11cf, {0x81, 0x6f, 0x00, 0x00, 0xc0, 0x20, 0x15, 0x6e}};
const GUID IID_IDirect3DRampDevice = {0xf2086b20, 0x259f, 0x11cf, {0xa3, 0x1a, 0x00, 0xaa, 0x00, 0xb9, 0x33, 0x56}};
const GUID IID_IDirect3DRGBDevice = {0xa4665c60, 0x2673, 0x11cf, {0xa3, 0x1a, 0x00, 0xaa, 0x00, 0xb9, 0x33, 0x56}};

Texture::Texture(Surface* surface) : SideOf(surface), m_surface(surface)
{
}

HRESULT Texture::GetHandle(IDirect3DDevice2*, D3DTEXTUREHANDLE* handle)
{
    *handle = (D3DTEXTUREHANDLE) (uintptr_t) m_surface;
    return D3D_OK;
}

HRESULT Texture::Load(IDirect3DTexture2* source)
{
    return m_surface->CopyFrom(*static_cast<Texture*>(source)->m_surface) ? D3D_OK : D3DERR_TEXTURE_LOAD_FAILED;
}

static void Describe(D3DDEVICEDESC& hardware)
{
    const DWORD blends = D3DPBLENDCAPS_ZERO | D3DPBLENDCAPS_ONE | D3DPBLENDCAPS_SRCCOLOR | D3DPBLENDCAPS_INVSRCCOLOR |
        D3DPBLENDCAPS_SRCALPHA | D3DPBLENDCAPS_INVSRCALPHA | D3DPBLENDCAPS_DESTALPHA | D3DPBLENDCAPS_INVDESTALPHA |
        D3DPBLENDCAPS_DESTCOLOR | D3DPBLENDCAPS_INVDESTCOLOR | D3DPBLENDCAPS_SRCALPHASAT |
        D3DPBLENDCAPS_BOTHSRCALPHA | D3DPBLENDCAPS_BOTHINVSRCALPHA;
    hardware = {};
    hardware.dwSize = sizeof(hardware);
    hardware.dwFlags = D3DDD_COLORMODEL | D3DDD_DEVCAPS | D3DDD_LIGHTINGCAPS | D3DDD_BCLIPPING |
        D3DDD_DEVICERENDERBITDEPTH | D3DDD_DEVICEZBUFFERBITDEPTH;
    hardware.dcmColorModel = D3DCOLOR_RGB;
    hardware.dwDevCaps = D3DDEVCAPS_TEXTUREVIDEOMEMORY;
    hardware.bClipping = TRUE;
    hardware.dlcLightingCaps.dwSize = sizeof(hardware.dlcLightingCaps);
    hardware.dlcLightingCaps.dwCaps =
        D3DLIGHTCAPS_POINT | D3DLIGHTCAPS_SPOT | D3DLIGHTCAPS_DIRECTIONAL | D3DLIGHTCAPS_PARALLELPOINT;
    hardware.dlcLightingCaps.dwNumLights = 8;
    hardware.dpcTriCaps.dwSize = sizeof(hardware.dpcTriCaps);
    hardware.dpcTriCaps.dwSrcBlendCaps = blends;
    hardware.dpcTriCaps.dwDestBlendCaps = blends & ~(D3DPBLENDCAPS_BOTHSRCALPHA | D3DPBLENDCAPS_BOTHINVSRCALPHA);
    hardware.dwDeviceRenderBitDepth = DDBD_16 | DDBD_24 | DDBD_32;
    hardware.dwDeviceZBufferBitDepth = DDBD_16 | DDBD_24;
    hardware.dwMinTextureWidth = hardware.dwMinTextureHeight = 1;
    hardware.dwMaxTextureWidth = hardware.dwMaxTextureHeight = 4096;
}

class Device : public Object<IDirect3DDevice2>
{
public:
    HRESULT AddViewport(IDirect3DViewport2*) override { return D3D_OK; }
    HRESULT BeginScene() override { return D3D_OK; }
    HRESULT DrawIndexedPrimitive(D3DPRIMITIVETYPE, D3DVERTEXTYPE, LPVOID, DWORD, WORD*, DWORD, DWORD) override
    {
        return D3D_OK;
    }
    HRESULT DrawPrimitive(D3DPRIMITIVETYPE, D3DVERTEXTYPE, LPVOID, DWORD, DWORD) override { return D3D_OK; }
    HRESULT EndScene() override { return D3D_OK; }

    // The game can use all of these. They come in the order of the recordings of the original, so that it makes the
    // same choices.
    HRESULT EnumTextureFormats(LPD3DENUMTEXTUREFORMATSCALLBACK callback, LPVOID context) override
    {
        static const DWORD formats[][5] = {
            {16, 0x7c00, 0x03e0, 0x001f, 0},          {16, 0x7c00, 0x03e0, 0x001f, 0x8000},
            {16, 0x0f00, 0x00f0, 0x000f, 0xf000},     {16, 0xf800, 0x07e0, 0x001f, 0},
            {32, 0xff0000, 0x00ff00, 0x0000ff, 0},    {32, 0xff0000, 0x00ff00, 0x0000ff, 0xff000000},
        };
        for (const DWORD* format : formats)
        {
            DDSURFACEDESC description = {};
            description.dwSize = sizeof(description);
            description.dwFlags = DDSD_CAPS | DDSD_PIXELFORMAT;
            description.ddsCaps.dwCaps = DDSCAPS_TEXTURE;
            DDPIXELFORMAT& pixel = description.ddpfPixelFormat;
            pixel.dwSize = sizeof(pixel);
            pixel.dwFlags = DDPF_RGB | (format[4] ? DDPF_ALPHAPIXELS : 0);
            pixel.dwRGBBitCount = format[0];
            pixel.dwRBitMask = format[1];
            pixel.dwGBitMask = format[2];
            pixel.dwBBitMask = format[3];
            pixel.dwRGBAlphaBitMask = format[4];
            if (callback(&description, context) != D3DENUMRET_OK)
                break;
        }
        return D3D_OK;
    }
    HRESULT GetCaps(D3DDEVICEDESC* hardware, D3DDEVICEDESC* software) override
    {
        Describe(*hardware);
        *software = {};
        software->dwSize = sizeof(*software);
        return D3D_OK;
    }
    HRESULT GetRenderState(D3DRENDERSTATETYPE state, DWORD* value) override
    {
        if ((unsigned) state >= STATE_COUNT)
            return DDERR_INVALIDPARAMS;
        *value = m_states[state];
        return D3D_OK;
    }
    HRESULT SetRenderState(D3DRENDERSTATETYPE state, DWORD value) override
    {
        if ((unsigned) state >= STATE_COUNT)
            return DDERR_INVALIDPARAMS;
        m_states[state] = value;
        return D3D_OK;
    }
    HRESULT SetCurrentViewport(IDirect3DViewport2*) override { return D3D_OK; }
    HRESULT SetLightState(D3DLIGHTSTATETYPE, DWORD) override { return D3D_OK; }
    HRESULT SetTransform(D3DTRANSFORMSTATETYPE, D3DMATRIX*) override { return D3D_OK; }

private:
    static const unsigned STATE_COUNT = 128;
    DWORD m_states[STATE_COUNT] = {};
};

class Material : public Object<IDirect3DMaterial2>
{
public:
    HRESULT GetHandle(IDirect3DDevice2*, D3DMATERIALHANDLE* handle) override
    {
        *handle = (D3DMATERIALHANDLE) (uintptr_t) this;
        return D3D_OK;
    }
    HRESULT SetMaterial(D3DMATERIAL*) override { return D3D_OK; }
};

class Viewport : public Object<IDirect3DViewport2>
{
public:
    HRESULT Clear(DWORD, D3DRECT*, DWORD) override { return D3D_OK; }
    HRESULT SetBackground(D3DMATERIALHANDLE) override { return D3D_OK; }
    HRESULT SetViewport2(D3DVIEWPORT2*) override { return D3D_OK; }
};

class Direct3D : public Object<IDirect3D2>
{
public:
    HRESULT CreateDevice(const GUID&, IDirectDrawSurface*, IDirect3DDevice2** device) override
    {
        *device = new Device;
        return D3D_OK;
    }
    HRESULT CreateMaterial(IDirect3DMaterial2** material, IUnknown*) override
    {
        *material = new Material;
        return D3D_OK;
    }
    HRESULT CreateViewport(IDirect3DViewport2** viewport, IUnknown*) override
    {
        *viewport = new Viewport;
        return D3D_OK;
    }
    HRESULT EnumDevices(LPD3DENUMDEVICESCALLBACK callback, LPVOID context) override
    {
        GUID guid = IID_IDirect3DHALDevice;
        char description[] = "The port";
        char name[] = "Direct3D HAL";
        D3DDEVICEDESC hardware;
        D3DDEVICEDESC software = {};
        Describe(hardware);
        software.dwSize = sizeof(software);
        callback(&guid, description, name, &hardware, &software, context);
        return D3D_OK;
    }
};

IDirect3D2* PortCreateDirect3D()
{
    return new Direct3D;
}
