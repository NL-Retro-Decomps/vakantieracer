// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
#ifndef PORT_RENDERER_H
#define PORT_RENDERER_H

// Draws with the graphics card, through SDL_GPU. Without PortStartRenderer all of this does nothing.

#include <stdint.h>
#include <vector>

struct SDL_Window;
struct RenderTarget;  // a screen, with its depth buffer
struct RenderTexture;

struct RenderVertex
{
    float m_x, m_y, m_z, m_w; // on the screen: -1 to 1, and the depth 0 to 1, all times w
    uint32_t m_color;         // as in Direct3D: alpha, red, green, blue from the highest byte
    uint32_t m_specular;      // the same; the alpha is 255 without fog and 0 when the fog hides it
    float m_u, m_v;
};

enum RenderMode
{
    RENDER_PLAIN,
    RENDER_TEXTURE,
    RENDER_TEXTURE_TIMES_COLOR
};

struct RenderState
{
    RenderMode m_mode;
    bool m_isLines;
    bool m_isWireframe;
    bool m_isBlended;
    int m_sourceBlend;      // D3DBLEND
    int m_destinationBlend; // D3DBLEND
    bool m_testsDepth;
    bool m_writesDepth;
    bool m_isSmooth; // the texture
    bool m_skipsKey; // the pixels with the color that is not drawn
    bool m_hasFog;
    uint32_t m_fogColor;
};

// With no window it draws only for PortReadTarget. False when this computer can't do it.
bool PortStartRenderer(SDL_Window* window);
void PortStopRenderer();
bool PortHasRenderer();

RenderTarget* PortCreateTarget(int width, int height);
void PortDeleteTarget(RenderTarget* target);

// Pixels are red, green, blue and alpha, a byte each. hasKey: the pixels with the color that is not drawn have alpha 0.
RenderTexture* PortCreateTexture(int width, int height, const uint8_t* pixels, bool hasAlpha, bool hasKey);
void PortDeleteTexture(RenderTexture* texture);

void PortClear(RenderTarget* target, bool clearsColor, uint32_t color, bool clearsDepth);

// Three vertices for a triangle, two for a line.
void PortDraw(RenderTarget* target, RenderTexture* texture, const RenderState& state, const RenderVertex* vertices,
              int count);

struct RenderArea
{
    int m_left, m_top, m_width, m_height;
};
void PortCopyTarget(RenderTarget* from, const RenderArea& part, RenderTarget* to, const RenderArea& place);

// The picture of a target as the game knows it, as in PortCreateTexture. Slow.
bool PortReadTarget(RenderTarget* target, uint8_t* pixels);

// The same with every pixel of the card, and what is beside the 4 by 3 of the game.
bool PortReadWholeTarget(RenderTarget* target, int& width, int& height, std::vector<uint8_t>& pixels);

void PortWriteTarget(RenderTarget* target, const uint8_t* pixels);

// Shows it in the window, as large as fits.
void PortShowTarget(RenderTarget* target);

#endif
