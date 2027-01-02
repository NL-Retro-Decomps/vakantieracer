// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
#include "picture.h"

#include <algorithm>

namespace menu
{

Picture Picture::Cut(const Area& part) const
{
    Picture result(part.m_width, part.m_height);
    for (int y = 0; y < part.m_height; y++)
        for (int x = 0; x < part.m_width; x++)
            if (x + part.m_left < m_width && y + part.m_top < m_height)
                result.m_pixels[y * part.m_width + x] = Get(x + part.m_left, y + part.m_top);
    return result;
}

static uint32_t GetNumber(const std::vector<unsigned char>& file, size_t place, int size)
{
    uint32_t number = 0;
    for (int i = 0; i < size; i++)
        number |= (uint32_t) file[place + i] << (i * 8);
    return number;
}

Picture ReadBmp(const std::vector<unsigned char>& file)
{
    if (file.size() < 54 || file[0] != 'B' || file[1] != 'M')
        return Picture();
    size_t pixels = GetNumber(file, 10, 4);
    size_t headerSize = GetNumber(file, 14, 4);
    int width = GetNumber(file, 18, 4);
    int height = GetNumber(file, 22, 4);
    int bits = GetNumber(file, 28, 2);
    bool isKnown = bits == 1 || bits == 4 || bits == 8 || bits == 24;
    if (!isKnown || GetNumber(file, 30, 4) || width <= 0 || height <= 0 || width > 4096 || height > 4096)
        return Picture();
    size_t lineSize = (width * bits + 31) / 32 * 4;
    size_t colors = 14 + headerSize;
    if (pixels > file.size() || lineSize * height > file.size() - pixels)
        return Picture();
    if (bits <= 8 && (colors > file.size() || file.size() - colors < (4u << bits)))
        return Picture();
    Picture picture(width, height);
    for (int y = 0; y < height; y++)
    {
        const unsigned char* line = &file[pixels + lineSize * (height - 1 - y)];
        for (int x = 0; x < width; x++)
        {
            const unsigned char* color = line + x * 3;
            if (bits <= 8)
            {
                int shift = 8 - bits - x * bits % 8;
                color = &file[colors + ((line[x * bits / 8] >> shift) & ((1 << bits) - 1)) * 4];
            }
            picture.m_pixels[y * width + x] = SOLID | color[0] << 16 | color[1] << 8 | color[2];
        }
    }
    return picture;
}

Canvas::Canvas(Picture& picture)
    : m_picture(&picture), m_x(0), m_y(0), m_clip({0, 0, picture.m_width, picture.m_height})
{
}

Canvas Canvas::GetPart(const Area& area) const
{
    Canvas part = *this;
    part.m_x += area.m_left;
    part.m_y += area.m_top;
    int left = std::max(part.m_x, m_clip.m_left);
    int top = std::max(part.m_y, m_clip.m_top);
    int right = std::min(part.m_x + area.m_width, m_clip.GetRight());
    int bottom = std::min(part.m_y + area.m_height, m_clip.GetBottom());
    part.m_clip = {left, top, std::max(0, right - left), std::max(0, bottom - top)};
    return part;
}

Color* Canvas::GetPixel(int x, int y)
{
    x += m_x;
    y += m_y;
    return m_clip.Has(x, y) ? &m_picture->m_pixels[y * m_picture->m_width + x] : NULL;
}

void Canvas::Fill(const Area& area, Color color)
{
    Canvas part = GetPart(area);
    for (int y = part.m_clip.m_top; y < part.m_clip.GetBottom(); y++)
    {
        Color* line = &m_picture->m_pixels[y * m_picture->m_width];
        std::fill(line + part.m_clip.m_left, line + part.m_clip.GetRight(), SOLID | color);
    }
}

void Canvas::Frame(const Area& area, Color color)
{
    Fill({area.m_left, area.m_top, area.m_width, 1}, color);
    Fill({area.m_left, area.GetBottom() - 1, area.m_width, 1}, color);
    Fill({area.m_left, area.m_top, 1, area.m_height}, color);
    Fill({area.GetRight() - 1, area.m_top, 1, area.m_height}, color);
}

void Canvas::Draw(const Picture& picture, int x, int y)
{
    Canvas part = GetPart({x, y, picture.m_width, picture.m_height});
    const Area& clip = part.m_clip;
    for (int row = clip.m_top; clip.m_width > 0 && row < clip.GetBottom(); row++)
    {
        const Color* from = &picture.m_pixels[(row - part.m_y) * picture.m_width + clip.m_left - part.m_x];
        std::copy(from, from + clip.m_width, &m_picture->m_pixels[row * m_picture->m_width + clip.m_left]);
    }
}

void Canvas::DrawTransparent(const Picture& picture, int x, int y, Color key)
{
    for (int i = 0; i < picture.m_height; i++)
        for (int j = 0; j < picture.m_width; j++)
            if (picture.Get(j, i) != (SOLID | key))
                if (Color* pixel = GetPixel(x + j, y + i))
                    *pixel = picture.Get(j, i);
}

void Canvas::DrawMasked(const Picture& picture, const Picture& mask)
{
    for (int y = 0; y < std::min(picture.m_height, mask.m_height); y++)
        for (int x = 0; x < std::min(picture.m_width, mask.m_width); x++)
            if (mask.Get(x, y) != SOLID)
                if (Color* pixel = GetPixel(x, y))
                    *pixel = picture.Get(x, y);
}

void Canvas::Stretch(const Picture& picture, const Area& area, bool isSmooth)
{
    if (picture.IsEmpty() || area.m_width <= 0 || area.m_height <= 0)
        return;
    if (area.m_width == picture.m_width && area.m_height == picture.m_height)
    {
        Draw(picture, area.m_left, area.m_top);
        return;
    }
    for (int y = 0; y < area.m_height; y++)
        for (int x = 0; x < area.m_width; x++)
        {
            Color* pixel = GetPixel(area.m_left + x, area.m_top + y);
            if (!pixel)
                continue;
            if (!isSmooth)
            {
                *pixel = picture.Get(x * picture.m_width / area.m_width, y * picture.m_height / area.m_height);
                continue;
            }
            // In 256ths of a pixel, from the middle of one to the middle of the next.
            int fromX = std::max(0, (2 * x + 1) * 128 * picture.m_width / area.m_width - 128);
            int fromY = std::max(0, (2 * y + 1) * 128 * picture.m_height / area.m_height - 128);
            int left = fromX >> 8, top = fromY >> 8;
            int right = std::min(left + 1, picture.m_width - 1);
            int bottom = std::min(top + 1, picture.m_height - 1);
            int partX = fromX & 255, partY = fromY & 255;
            Color result = SOLID;
            for (int shift = 0; shift < 24; shift += 8)
            {
                int above = (picture.Get(left, top) >> shift & 255) * (256 - partX) +
                            (picture.Get(right, top) >> shift & 255) * partX;
                int below = (picture.Get(left, bottom) >> shift & 255) * (256 - partX) +
                            (picture.Get(right, bottom) >> shift & 255) * partX;
                result |= (Color) ((above * (256 - partY) + below * partY) >> 16) << shift;
            }
            *pixel = result;
        }
}

void Canvas::Mix(int x, int y, Color color, int part)
{
    Color* pixel = GetPixel(x, y);
    if (!pixel)
        return;
    Color result = SOLID;
    for (int shift = 0; shift < 24; shift += 8)
    {
        int old = *pixel >> shift & 255;
        int wanted = color >> shift & 255;
        result |= (Color) (old + (wanted - old) * part / 255) << shift;
    }
    *pixel = result;
}

} // namespace menu
