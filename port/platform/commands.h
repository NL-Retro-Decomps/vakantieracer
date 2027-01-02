// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
#ifndef PORT_COMMANDS_H
#define PORT_COMMANDS_H

#include <vector>

#include "enhanced.h"
#include "renderer.h"

// What the game drew since the last time that the graphics card got it. renderer.cpp gives it to the card, or in a
// browser renderer_web.cpp.

// What the two renderers know of a screen. The game draws on one of m_gameWidth by m_gameHeight; the card can have it
// larger and wider.
struct TargetShape
{
    int m_gameWidth;
    int m_gameHeight;
    PictureShape m_shape;
};

// In the renderers.
TargetShape& GetShape(RenderTarget* target);
void ReshapeTarget(RenderTarget* target, const PictureShape& shape); // what was on it is gone
bool ReadPixels(RenderTarget* target, uint8_t* pixels);             // all of it

// The smaller versions of a texture, for where it is far away. Only a few: many textures have several pictures in them,
// which would mix in the smallest ones.
const int TEXTURE_LEVELS = 4; // with the texture itself
struct TextureLevel
{
    int m_width;
    int m_height;
    std::vector<uint8_t> m_pixels;
};
std::vector<TextureLevel> MakeLevels(int width, int height, const uint8_t* pixels);

// Where a picture goes in the window: as large as fits. The screens of that time were 4 by 3, whatever their pixels.
RenderArea PortFitPicture(const PictureShape& shape, int windowWidth, int windowHeight);

enum CommandType
{
    COMMAND_CLEAR,
    COMMAND_DRAW,
    COMMAND_COPY
};

struct Command
{
    CommandType m_type;
    RenderTarget* m_target;
    bool m_clearsColor;
    bool m_clearsDepth;
    uint32_t m_color;
    RenderTexture* m_texture;
    RenderState m_state;
    int m_first;
    int m_count;
    RenderTarget* m_from;
    RenderArea m_part;  // in pixels of the card
    RenderArea m_place; // the same
};

// These are never deleted: the game still deletes pictures after the end of main.
extern std::vector<Command>& g_renderCommands;
extern std::vector<RenderVertex>& g_renderVertices;

#endif
