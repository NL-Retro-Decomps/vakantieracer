// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
#include "text.h"

#include <algorithm>
#include <ft2build.h>
#include <map>
#include FT_FREETYPE_H
#include FT_TRUETYPE_TABLES_H

namespace menu
{

// The characters 128 to 159 of Windows-1252. The others have the same number in Unicode.
static const unsigned short g_specials[32] = {
    0x20ac, 0x81, 0x201a, 0x192, 0x201e, 0x2026, 0x2020, 0x2021, 0x2c6, 0x2030, 0x160,
    0x2039, 0x152, 0x8d, 0x17d, 0x8f, 0x90, 0x2018, 0x2019, 0x201c, 0x201d, 0x2022,
    0x2013, 0x2014, 0x2dc, 0x2122, 0x161, 0x203a, 0x153, 0x9d, 0x17e, 0x178};

static unsigned int ToUnicode(unsigned char letter)
{
    return letter >= 128 && letter < 160 ? g_specials[letter - 128] : letter;
}

struct Glyph
{
    int m_left, m_top, m_width, m_height, m_advance;
    std::vector<unsigned char> m_pixels;
};

struct Face
{
    FT_Face m_face = NULL;
    std::vector<unsigned char> m_file; // FreeType reads from it all the time
    std::map<int, Glyph> m_glyphs;     // by size and letter
};

static FT_Library g_library;
static Face g_faces[FONT_COUNT];

bool LoadFont(FontFace index, const std::vector<unsigned char>& file)
{
    if (!g_library && FT_Init_FreeType(&g_library))
        return false;
    Face& face = g_faces[index];
    FT_Done_Face(face.m_face);
    face.m_face = NULL;
    face.m_glyphs.clear();
    face.m_file = file;
    return !FT_New_Memory_Face(g_library, face.m_file.data(), face.m_file.size(), 0, &face.m_face);
}

static Face* GetFace(const Font& font)
{
    Face& face = g_faces[font.m_face];
    if (!face.m_face || FT_Set_Pixel_Sizes(face.m_face, 0, font.m_size))
        return NULL;
    return &face;
}

// Draws it a second time, one pixel further.
static void MakeBold(Glyph& glyph)
{
    Glyph bold = glyph;
    bold.m_width++;
    bold.m_advance++;
    bold.m_pixels.assign(bold.m_width * bold.m_height, 0);
    for (int y = 0; y < glyph.m_height; y++)
        for (int x = 0; x < glyph.m_width; x++)
            for (int i = 0; i < 2; i++)
            {
                unsigned char& pixel = bold.m_pixels[y * bold.m_width + x + i];
                pixel = std::max(pixel, glyph.m_pixels[y * glyph.m_width + x]);
            }
    glyph = bold;
}

static const Glyph& GetGlyph(const Font& font, unsigned char letter)
{
    static const Glyph nothing = {};
    Face& face = g_faces[font.m_face];
    int key = font.m_size << 9 | font.m_isBold << 8 | letter;
    auto found = face.m_glyphs.find(key);
    if (found != face.m_glyphs.end())
        return found->second;
    if (!GetFace(font) || FT_Load_Char(face.m_face, ToUnicode(letter), FT_LOAD_RENDER | FT_LOAD_NO_BITMAP))
        return nothing;
    FT_GlyphSlot slot = face.m_face->glyph;
    Glyph glyph = {slot->bitmap_left, slot->bitmap_top, (int) slot->bitmap.width, (int) slot->bitmap.rows,
                   (int) (slot->advance.x + 32) >> 6, {}};
    for (int y = 0; y < glyph.m_height; y++)
        for (int x = 0; x < glyph.m_width; x++)
            glyph.m_pixels.push_back(slot->bitmap.buffer[y * slot->bitmap.pitch + x]);
    if (font.m_isBold)
        MakeBold(glyph);
    return face.m_glyphs[key] = glyph;
}

// The table VDMX of a font has the height of its lines for each size, which is not always the rounded size.
static bool ReadHeights(Face& face, int size, int& above, int& below)
{
    std::vector<unsigned char> table;
    FT_ULong length = 0;
    const FT_ULong TAG = FT_MAKE_TAG('V', 'D', 'M', 'X');
    if (FT_Load_Sfnt_Table(face.m_face, TAG, 0, NULL, &length))
        return false;
    table.resize(length);
    if (FT_Load_Sfnt_Table(face.m_face, TAG, 0, table.data(), &length))
        return false;
    auto read = [&](size_t place) { return place + 2 > length ? 0 : table[place] << 8 | table[place + 1]; };
    int ratioCount = read(4);
    for (int i = 0; i < ratioCount; i++)
    {
        // Pixels that are as wide as high, or any.
        size_t ratio = 6 + i * 4;
        if (ratio + 4 > length || table[ratio + 1] < table[ratio + 2] || table[ratio + 1] > table[ratio + 3])
            continue;
        size_t group = read(6 + ratioCount * 4 + i * 2);
        int count = read(group);
        for (size_t row = group + 4; count > 0; row += 6, count--)
            if (read(row) == size)
            {
                above = (short) read(row + 2);
                below = -(short) read(row + 4);
                return true;
            }
    }
    return false;
}

// The height of a line is that of the two parts that Windows gives a font, above and below the line.
static int GetPart(const Font& font, bool isAbove)
{
    static std::map<int, std::pair<int, int>> known;
    int key = font.m_size << 8 | font.m_face;
    auto found = known.find(key);
    if (found == known.end())
    {
        Face* face = GetFace(font);
        if (!face)
            return 0;
        int above = 0;
        int below = 0;
        TT_OS2* table = (TT_OS2*) FT_Get_Sfnt_Table(face->m_face, FT_SFNT_OS2);
        if (!ReadHeights(*face, font.m_size, above, below) && table)
        {
            FT_Fixed scale = face->m_face->size->metrics.y_scale;
            above = (FT_MulFix(table->usWinAscent, scale) + 32) >> 6;
            below = (FT_MulFix(table->usWinDescent, scale) + 32) >> 6;
        }
        found = known.insert({key, {above, below}}).first;
    }
    return isAbove ? found->second.first : found->second.second;
}

int GetLineHeight(const Font& font)
{
    return GetPart(font, true) + GetPart(font, false);
}

int GetAscent(const Font& font)
{
    return GetPart(font, true);
}

int GetTextWidth(const Font& font, const std::string& text)
{
    int width = 0;
    for (char letter : text)
        width += GetGlyph(font, letter).m_advance;
    return width;
}

// The lines of a text in this width. A space at the end of a line may stick out.
static std::vector<std::string> Wrap(const Font& font, const std::string& text, int width)
{
    std::vector<std::string> lines;
    std::string line;
    for (size_t start = 0; start < text.size();)
    {
        size_t end = text.find(' ', start);
        end = end == std::string::npos ? text.size() : end;
        std::string word = text.substr(start, end - start);
        if (!line.empty() && GetTextWidth(font, line + word) > width)
        {
            lines.push_back(line);
            line.clear();
        }
        line += word;
        for (start = end; start < text.size() && text[start] == ' '; start++)
            line += ' ';
    }
    lines.push_back(line);
    for (std::string& done : lines)
        done.erase(done.find_last_not_of(' ') + 1);
    return lines;
}

int GetWrappedHeight(const Font& font, const std::string& text, int width)
{
    return Wrap(font, text, width).size() * GetLineHeight(font);
}

static void DrawLine(Canvas& canvas, const Font& font, const std::string& text, int x, int y)
{
    y += GetPart(font, true);
    for (char letter : text)
    {
        const Glyph& glyph = GetGlyph(font, letter);
        for (int i = 0; i < glyph.m_height; i++)
            for (int j = 0; j < glyph.m_width; j++)
                if (int part = glyph.m_pixels[i * glyph.m_width + j])
                    canvas.Mix(x + glyph.m_left + j, y - glyph.m_top + i, font.m_color, part);
        x += glyph.m_advance;
    }
}

void DrawText(Canvas& canvas, const Font& font, const std::string& text, const Area& area, int flags)
{
    std::vector<std::string> lines;
    if (flags & TEXT_WRAP)
        lines = Wrap(font, text, area.m_width);
    else
        lines.push_back(text);
    Canvas part = canvas.GetPart(area);
    int height = GetLineHeight(font);
    int y = flags & TEXT_MIDDLE && !(flags & TEXT_WRAP) ? area.m_height / 2 - height / 2 : 0;
    for (const std::string& line : lines)
    {
        int left = area.m_width - GetTextWidth(font, line);
        DrawLine(part, font, line, flags & TEXT_CENTER ? left / 2 : flags & TEXT_RIGHT ? left : 0, y);
        y += height;
    }
}

std::string ToUtf8(const std::string& text)
{
    std::string result;
    for (unsigned char letter : text)
    {
        unsigned int code = ToUnicode(letter);
        if (code < 0x80)
            result += (char) code;
        else if (code < 0x800)
            result += {(char) (0xc0 | code >> 6), (char) (0x80 | (code & 63))};
        else
            result += {(char) (0xe0 | code >> 12), (char) (0x80 | (code >> 6 & 63)), (char) (0x80 | (code & 63))};
    }
    return result;
}

std::string FromUtf8(const std::string& text)
{
    std::string result;
    for (size_t i = 0; i < text.size();)
    {
        unsigned char first = text[i++];
        int more = first < 0x80 ? 0 : first < 0xe0 ? 1 : first < 0xf0 ? 2 : 3;
        unsigned int code = more ? first & (0x3f >> more) : first;
        for (; more && i < text.size(); more--)
            code = code << 6 | (text[i++] & 63);
        if (more)
            break; // half a letter
        for (int letter = ' '; letter < 256; letter++)
            if (ToUnicode(letter) == code)
                result += (char) letter;
    }
    return result;
}

} // namespace menu
