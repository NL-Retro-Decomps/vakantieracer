// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
#ifndef PORT_SURFACE_H
#define PORT_SURFACE_H

#include <d3d.h>
#include <vector>

#include "object.h"
#include "renderer.h"

class Surface;

// A picture as a texture. Its handle is the surface.
class Texture : public SideOf<IDirect3DTexture2>
{
public:
    explicit Texture(Surface* surface);
    HRESULT GetHandle(IDirect3DDevice2* device, D3DTEXTUREHANDLE* handle) override;
    HRESULT Load(IDirect3DTexture2* source) override;

private:
    Surface* m_surface;
};

// A picture in memory. The screens are such pictures too, and have a second copy on the graphics card once something is
// drawn there. What was changed last is copied to the other one when the game asks for that.
class Surface : public Object<IDirectDrawSurface2>
{
public:
    explicit Surface(const DDSURFACEDESC& description);

    HRESULT QueryInterface(const GUID& id, void** object) override;
    HRESULT AddAttachedSurface(IDirectDrawSurface* surface) override;
    HRESULT Blt(RECT* to, IDirectDrawSurface* source, RECT* from, DWORD flags, DDBLTFX* effects) override;
    HRESULT Flip(IDirectDrawSurface* target, DWORD flags) override;
    HRESULT GetAttachedSurface(DDSCAPS* caps, IDirectDrawSurface** surface) override;
    HRESULT GetDC(HDC* dc) override;
    HRESULT GetPixelFormat(DDPIXELFORMAT* format) override;
    HRESULT GetSurfaceDesc(DDSURFACEDESC* description) override;
    HRESULT IsLost() override;
    HRESULT Lock(RECT* area, DDSURFACEDESC* description, DWORD flags, HANDLE event) override;
    HRESULT ReleaseDC(HDC dc) override;
    HRESULT Restore() override;
    HRESULT SetClipper(IDirectDrawClipper* clipper) override;
    HRESULT SetColorKey(DWORD flags, DDCOLORKEY* key) override;
    HRESULT SetPalette(IDirectDrawPalette* palette) override;
    HRESULT Unlock(LPVOID pixels) override;

    bool CopyFrom(const Surface& source);

    // To draw on with the graphics card. NULL without one.
    RenderTarget* GetTargetToDraw();
    // The picture as a texture. NULL without a graphics card.
    RenderTexture* GetRenderTexture();

private:
    RenderTarget* GetTarget();
    void UpdateMemory();
    void MarkMemoryChanged();
    bool CopyOnCard(Surface& source, const RECT& part, const RECT& area);
    void Show();
    ~Surface() override;

    DDSURFACEDESC m_description;
    std::vector<BYTE> m_pixels;
    DDCOLORKEY m_colorKey;
    bool m_hasColorKey;
    RenderTarget* m_target;
    bool m_isTargetOld;
    bool m_isMemoryOld;
    RenderTexture* m_renderTexture;
    Surface* m_back;             // the screen that a flip shows
    IDirectDrawSurface* m_depth; // the depth buffer
    Texture m_texture;
};

#endif
