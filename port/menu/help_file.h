// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
#ifndef MENU_HELP_FILE_H
#define MENU_HELP_FILE_H

#include <map>
#include <string>
#include <vector>

#include "picture.h"

namespace menu
{

// A help file (.hlp) of Windows 95. This reads what VRacer.hlp uses: texts that aren't packed, tables and pictures, but
// no links. All distances are in half points, 144 in an inch.

struct HelpFont
{
    bool m_isBold = false;
    bool m_isSymbol = false; // of the font with symbols instead of letters
    int m_size = 20;
    Color m_color = 0;
};

// A piece of a paragraph.
struct HelpPiece
{
    enum Kind
    {
        TEXT,
        TAB,
        LINE_END,
        PICTURE
    };

    Kind m_kind;
    std::string m_text; // in Windows-1252
    int m_font;
    int m_picture;
};

struct HelpParagraph
{
    int m_above = 0, m_below = 0; // space
    int m_left = 0, m_right = 0;
    int m_first = 0; // how much further to the right the first line starts
    std::vector<int> m_tabs;
    std::vector<HelpPiece> m_pieces;
    int m_font = 0; // at its end: for the height of an empty one
};

struct HelpColumn
{
    int m_gap = 0; // in front of it
    int m_width = 0; // 0: all there is
    std::vector<HelpParagraph> m_paragraphs;
};

// Part of a page: a row of a table, or text in one column.
struct HelpBlock
{
    bool m_isHeading; // it stays at the top
    std::vector<HelpColumn> m_columns;
};

struct HelpTopic
{
    std::string m_title;
    std::vector<HelpBlock> m_blocks;
};

struct HelpFile
{
    std::string m_title;
    Color m_back = 0xffffff;
    Color m_headingBack = 0xffffff;
    std::vector<HelpFont> m_fonts;
    std::vector<Picture> m_pictures;
    std::vector<HelpTopic> m_topics;
    std::map<int, int> m_contexts;       // the topic for each number that a program can ask for
    std::map<unsigned int, int> m_names; // and for each name, made into a number

    // -1 when it isn't there.
    int FindName(const std::string& name) const;
};

// False when it isn't such a file, or uses something else.
bool ReadHelpFile(const std::vector<unsigned char>& data, HelpFile& help);

// A line of the list of contents (.cnt) that goes with it.
struct HelpEntry
{
    std::string m_title;
    std::string m_name; // of the topic; empty for a heading
};

std::vector<HelpEntry> ReadHelpContents(const std::vector<unsigned char>& data);

} // namespace menu

#endif
