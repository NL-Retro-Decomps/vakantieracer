// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
#ifndef PORT_COMMANDS_H
#define PORT_COMMANDS_H

#include <vector>

#include "renderer.h"

// What the game drew since the last time that the graphics card got it. renderer.cpp gives it to the card, or in a
// browser renderer_web.cpp.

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
    RenderArea m_part;
    RenderArea m_place;
};

// These are never deleted: the game still deletes pictures after the end of main.
extern std::vector<Command>& g_renderCommands;
extern std::vector<RenderVertex>& g_renderVertices;

#endif
