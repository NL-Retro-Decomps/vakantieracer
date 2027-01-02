// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
#ifndef MENU_PICTURE_H
#define MENU_PICTURE_H

#include <stdint.h>
#include <string>
#include <vector>

namespace menu
{

// Pictures, and drawing in them.

// As COLORREF: red in the lowest byte, then green and blue. The highest byte is 255 in a picture.
typedef uint32_t Color;

const Color SOLID = 0xff000000;

struct Area
{
    int m_left, m_top, m_width, m_height;

    int GetRight() const { return m_left + m_width; }
    int GetBottom() const { return m_top + m_height; }
    bool Has(int x, int y) const { return x >= m_left && x < GetRight() && y >= m_top && y < GetBottom(); }
};

struct Picture
{
    int m_width = 0;
    int m_height = 0;
    std::vector<Color> m_pixels;

    Picture() {}
    Picture(int width, int height) : m_width(width), m_height(height), m_pixels(width * height, SOLID) {}
    bool IsEmpty() const { return m_pixels.empty(); }
    Color Get(int x, int y) const { return m_pixels[y * m_width + x]; }
    // What Windows leaves out of a transparent picture: the color at the bottom left.
    Color GetKey() const { return IsEmpty() ? 0 : Get(0, m_height - 1); }
    Picture Cut(const Area& part) const;
};

// A .bmp file with 1, 4, 8 or 24 bits for a pixel, not compressed. Empty when it is something else.
Picture ReadBmp(const std::vector<unsigned char>& file);

// Part of a picture to draw in, with its own 0, 0.
class Canvas
{
public:
    explicit Canvas(Picture& picture);

    Canvas GetPart(const Area& area) const;

    void Fill(const Area& area, Color color);
    void Frame(const Area& area, Color color);
    void Draw(const Picture& picture, int x, int y);
    // Leaves out the pixels with this color.
    void DrawTransparent(const Picture& picture, int x, int y, Color key);
    // Only where the mask isn't black.
    void DrawMasked(const Picture& picture, const Picture& mask);
    // In another size. isSmooth: with the colors in between.
    void Stretch(const Picture& picture, const Area& area, bool isSmooth);
    // Mixes the color with what is there; 255 covers it.
    void Mix(int x, int y, Color color, int part);

private:
    Picture* m_picture;
    int m_x, m_y;
    Area m_clip; // in the picture

    Color* GetPixel(int x, int y);
};

} // namespace menu

#endif
