// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
#include "commands.h"

#include <string.h>

#include "port.h"

std::vector<Command>& g_renderCommands = *new std::vector<Command>;
std::vector<RenderVertex>& g_renderVertices = *new std::vector<RenderVertex>;

void PortClear(RenderTarget* target, bool clearsColor, uint32_t color, bool clearsDepth)
{
    if (!target || (!clearsColor && !clearsDepth))
        return;
    // A picture starts with this, so here it can get another shape.
    TargetShape& screen = GetShape(target);
    int width = 0, height = 0;
    PortGetWindowSize(width, height);
    PictureShape shape = PortGetShape(screen.m_gameWidth, screen.m_gameHeight, width, height, PortGetEnhanced());
    if (!(shape == screen.m_shape))
        ReshapeTarget(target, shape);
    PortSetSideSpace((float) shape.m_left / shape.m_middle);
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
    // In Direct3D a whole number is the middle of a pixel, on today's cards its corner. That makes half a pixel.
    const PictureShape& shape = GetShape(target).m_shape;
    float middle = (float) shape.m_middle / shape.m_width;
    for (size_t i = first; i < g_renderVertices.size(); i++)
    {
        RenderVertex& vertex = g_renderVertices[i];
        vertex.m_x = vertex.m_x * middle + vertex.m_w / shape.m_width;
        vertex.m_y -= vertex.m_w / shape.m_height;
    }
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

static RenderArea ToPixels(const RenderArea& area, const TargetShape& screen)
{
    const PictureShape& shape = screen.m_shape;
    int left = area.m_left * shape.m_middle / screen.m_gameWidth;
    int top = area.m_top * shape.m_height / screen.m_gameHeight;
    int right = (area.m_left + area.m_width) * shape.m_middle / screen.m_gameWidth;
    int bottom = (area.m_top + area.m_height) * shape.m_height / screen.m_gameHeight;
    return {shape.m_left + left, top, right - left, bottom - top};
}

static bool IsWhole(const RenderArea& area, const TargetShape& screen)
{
    return !area.m_left && !area.m_top && area.m_width == screen.m_gameWidth && area.m_height == screen.m_gameHeight;
}

void PortCopyTarget(RenderTarget* from, const RenderArea& part, RenderTarget* to, const RenderArea& place)
{
    if (!from || !to)
        return;
    Command command = {};
    command.m_type = COMMAND_COPY;
    command.m_from = from;
    command.m_target = to;
    const PictureShape& shape = GetShape(from).m_shape;
    if (IsWhole(part, GetShape(from)) && IsWhole(place, GetShape(to)))
    {
        // With what is beside it.
        PictureShape copy = shape;
        copy.m_hasSamples = false;
        if (!(GetShape(to).m_shape == copy))
            ReshapeTarget(to, copy);
        command.m_part = command.m_place = {0, 0, shape.m_width, shape.m_height};
    }
    else
    {
        command.m_part = ToPixels(part, GetShape(from));
        command.m_place = ToPixels(place, GetShape(to));
    }
    g_renderCommands.push_back(command);
}

std::vector<TextureLevel> MakeLevels(int width, int height, const uint8_t* pixels)
{
    std::vector<TextureLevel> levels;
    for (int level = 1; level < TEXTURE_LEVELS && width > 1 && height > 1; level++)
    {
        TextureLevel next = {width / 2, height / 2, std::vector<uint8_t>(width / 2 * (height / 2) * 4)};
        for (int y = 0; y < next.m_height; y++)
        {
            for (int x = 0; x < next.m_width; x++)
            {
                // Four pixels to one. What can't be seen doesn't count for the color.
                const uint8_t* top = pixels + (y * 2 * width + x * 2) * 4;
                const uint8_t* four[] = {top, top + 4, top + width * 4, top + width * 4 + 4};
                int alpha = 0, sums[3] = {}, plain[3] = {};
                for (const uint8_t* pixel : four)
                {
                    alpha += pixel[3];
                    for (int i = 0; i < 3; i++)
                    {
                        sums[i] += pixel[i] * pixel[3];
                        plain[i] += pixel[i];
                    }
                }
                uint8_t* to = &next.m_pixels[(y * next.m_width + x) * 4];
                for (int i = 0; i < 3; i++)
                    to[i] = alpha ? (sums[i] + alpha / 2) / alpha : plain[i] / 4;
                to[3] = (alpha + 2) / 4;
            }
        }
        width = next.m_width;
        height = next.m_height;
        levels.push_back(std::move(next));
        pixels = levels.back().m_pixels.data();
    }
    return levels;
}

RenderArea PortFitPicture(const PictureShape& shape, int windowWidth, int windowHeight)
{
    float ratio = 4.0f / 3.0f * shape.m_width / shape.m_middle;
    int width = windowWidth;
    int height = (int) (windowWidth / ratio + 0.5f);
    if (height > windowHeight)
    {
        height = windowHeight;
        width = (int) (windowHeight * ratio + 0.5f);
        if (width > windowWidth)
            width = windowWidth;
    }
    return {(windowWidth - width) / 2, (windowHeight - height) / 2, width, height};
}

bool PortReadTarget(RenderTarget* target, uint8_t* pixels)
{
    if (!target)
        return false;
    const TargetShape& screen = GetShape(target);
    if (screen.m_shape == PortGetPlainShape(screen.m_gameWidth, screen.m_gameHeight))
        return ReadPixels(target, pixels);
    // The part that the game knows, in its size.
    RenderTarget* small = PortCreateTarget(screen.m_gameWidth, screen.m_gameHeight);
    Command copy = {};
    copy.m_type = COMMAND_COPY;
    copy.m_from = target;
    copy.m_target = small;
    copy.m_part = {screen.m_shape.m_left, 0, screen.m_shape.m_middle, screen.m_shape.m_height};
    copy.m_place = {0, 0, screen.m_gameWidth, screen.m_gameHeight};
    g_renderCommands.push_back(copy);
    bool isRead = ReadPixels(small, pixels);
    PortDeleteTarget(small);
    return isRead;
}

bool PortReadWholeTarget(RenderTarget* target, int& width, int& height, std::vector<uint8_t>& pixels)
{
    if (!target)
        return false;
    width = GetShape(target).m_shape.m_width;
    height = GetShape(target).m_shape.m_height;
    pixels.resize(width * height * 4);
    return ReadPixels(target, pixels.data());
}
