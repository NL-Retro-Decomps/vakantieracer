// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 The Grachten Racer decomp contributors
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
// From the port of Grachten Racer (https://github.com/NL-Retro-Decomps/grachtenracer), changed for this game.
#include "enhanced.h"

#include <algorithm>
#include <string>
#include <windows.h>

#include "port.h"

static const char INI[] = "window.ini";
static const char SECTION[] = "ENHANCED";
static const Enhanced DEFAULT = {true, true, VIEW_TWICE, EDGES_SMOOTH, true};
static const Enhanced ORIGINAL = {};

static Enhanced g_choices;
static bool g_isLoaded;
static float g_sideSpace;
static float g_shift;

static int Read(const char* key, int count, int value)
{
    int read = GetPrivateProfileIntA(SECTION, key, value, INI);
    return read >= 0 && read < count ? read : value;
}

Enhanced PortLoadEnhanced()
{
    Enhanced choices;
    choices.m_isOn = Read("ON", 2, DEFAULT.m_isOn);
    choices.m_isWide = Read("WIDE", 2, DEFAULT.m_isWide);
    choices.m_view = Read("VIEW", VIEW_COUNT, DEFAULT.m_view);
    choices.m_edges = Read("EDGES", EDGES_COUNT, DEFAULT.m_edges);
    choices.m_isSharp = Read("SHARP", 2, DEFAULT.m_isSharp);
    return choices;
}

void PortSaveEnhanced(const Enhanced& choices)
{
    const std::pair<const char*, int> values[] = {{"ON", choices.m_isOn}, {"WIDE", choices.m_isWide},
        {"VIEW", choices.m_view}, {"EDGES", choices.m_edges}, {"SHARP", choices.m_isSharp}};
    for (const auto& value : values)
        WritePrivateProfileStringA(SECTION, value.first, std::to_string(value.second).c_str(), INI);
}

void PortUseEnhanced(const Enhanced& choices)
{
    g_choices = choices;
    g_isLoaded = true;
}

const Enhanced& PortGetEnhanced()
{
    int width, height;
    if (!PortGetWindowSize(width, height))
        return ORIGINAL;
    if (!g_isLoaded)
        PortUseEnhanced(PortLoadEnhanced());
    return g_choices.m_isOn ? g_choices : ORIGINAL;
}

void PortSwitchEnhanced()
{
    PortGetEnhanced();
    g_choices.m_isOn = !g_choices.m_isOn;
    PortSaveEnhanced(g_choices);
}

bool PictureShape::operator==(const PictureShape& other) const
{
    return m_width == other.m_width && m_height == other.m_height && m_left == other.m_left &&
        m_middle == other.m_middle && m_hasSamples == other.m_hasSamples;
}

PictureShape PortGetPlainShape(int width, int height)
{
    return {width, height, 0, width, false};
}

PictureShape PortGetShape(int width, int height, int windowWidth, int windowHeight, const Enhanced& choices)
{
    if (!choices.m_isOn || windowWidth < 4 || windowHeight < 3)
        return PortGetPlainShape(width, height);
    // The largest 4 by 3 that fits. What is left above and below a narrow window stays black.
    PictureShape shape;
    shape.m_height = std::min(windowHeight, windowWidth * 3 / 4);
    shape.m_middle = std::min(windowWidth, windowHeight * 4 / 3);
    shape.m_width = choices.m_isWide ? windowWidth : shape.m_middle;
    shape.m_hasSamples = choices.m_edges != EDGES_ORIGINAL;
    const int LARGEST = 8192; // every card can do this
    if (choices.m_edges == EDGES_SMOOTHER && shape.m_width * 2 <= LARGEST && shape.m_height * 2 <= LARGEST)
    {
        shape.m_width *= 2;
        shape.m_height *= 2;
        shape.m_middle *= 2;
    }
    shape.m_left = (shape.m_width - shape.m_middle) / 2;
    return shape;
}

float PortGetSideSpace()
{
    return g_sideSpace;
}

void PortSetSideSpace(float space)
{
    g_sideSpace = space;
}

int PortGetVisibleChunks(int count, int all)
{
    int times = PortGetEnhanced().m_view == VIEW_FOUR_TIMES ? 4 : PortGetEnhanced().m_view == VIEW_TWICE ? 2 : 1;
    return std::max(count, std::min(count * times, all - 1));
}

void PortPlaceInstrument(float x)
{
    const float RIGHT = 0.55f; // the lap time, the speedometer and what belongs to it are all beyond this
    g_shift = x > RIGHT ? 2.0f * g_sideSpace : 0.0f;
}

float PortGetShift()
{
    return g_shift;
}
