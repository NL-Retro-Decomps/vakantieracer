// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
#include "commands.h"

#include <string.h>

std::vector<Command>& g_renderCommands = *new std::vector<Command>;
std::vector<RenderVertex>& g_renderVertices = *new std::vector<RenderVertex>;

void PortClear(RenderTarget* target, bool clearsColor, uint32_t color, bool clearsDepth)
{
    if (!target || (!clearsColor && !clearsDepth))
        return;
    Command command = {};
    command.m_type = COMMAND_CLEAR;
    command.m_target = target;
    command.m_clearsColor = clearsColor;
    command.m_clearsDepth = clearsDepth;
    command.m_color = color;
    g_renderCommands.push_back(command);
}

void PortDraw(RenderTarget* target, RenderTexture* texture, const RenderState& state, const RenderVertex* vertices,
              int count)
{
    if (!target || !count)
        return;
    int first = g_renderVertices.size();
    g_renderVertices.insert(g_renderVertices.end(), vertices, vertices + count);
    if (!g_renderCommands.empty())
    {
        Command& last = g_renderCommands.back();
        if (last.m_type == COMMAND_DRAW && last.m_target == target && last.m_texture == texture &&
            !memcmp(&last.m_state, &state, sizeof(state)))
        {
            last.m_count += count;
            return;
        }
    }
    Command command = {};
    command.m_type = COMMAND_DRAW;
    command.m_target = target;
    command.m_texture = texture;
    memcpy(&command.m_state, &state, sizeof(state));
    command.m_first = first;
    command.m_count = count;
    g_renderCommands.push_back(command);
}

void PortCopyTarget(RenderTarget* from, const RenderArea& part, RenderTarget* to, const RenderArea& place)
{
    if (!from || !to)
        return;
    Command command = {};
    command.m_type = COMMAND_COPY;
    command.m_from = from;
    command.m_part = part;
    command.m_target = to;
    command.m_place = place;
    g_renderCommands.push_back(command);
}
