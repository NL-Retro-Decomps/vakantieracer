// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
#ifndef MENU_TEXT_H
#define MENU_TEXT_H

#include <string>

#include "picture.h"

namespace menu
{

// Text, drawn as Windows does it: with the two fonts that are in Menu.exe. Texts are in the character set of the game,
// Windows-1252.

enum FontFace
{
    FONT_IMPACT,
    FONT_ARIAL,
    FONT_COUNT
};

struct Font
{
    FontFace m_face = FONT_ARIAL;
    int m_size = 11; // in pixels
    Color m_color = 0;
    bool m_isBold = false; // made from the normal one, as Windows does without a bold font
};

enum TextFlags
{
    TEXT_LEFT = 0,
    TEXT_CENTER = 1,
    TEXT_RIGHT = 2,
    TEXT_MIDDLE = 4, // from top to bottom, for one line
    TEXT_WRAP = 8
};

// Takes the file of a font. False when it isn't one.
bool LoadFont(FontFace face, const std::vector<unsigned char>& file);

int GetTextWidth(const Font& font, const std::string& text);
int GetLineHeight(const Font& font);
int GetAscent(const Font& font); // the part of it above the line

// How high the text gets in this width.
int GetWrappedHeight(const Font& font, const std::string& text, int width);

void DrawText(Canvas& canvas, const Font& font, const std::string& text, const Area& area, int flags);

// Between the character set of the game and what SDL uses.
std::string ToUtf8(const std::string& text);
std::string FromUtf8(const std::string& text);

} // namespace menu

#endif
