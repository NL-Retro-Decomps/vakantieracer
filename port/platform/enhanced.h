// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 The Grachten Racer decomp contributors
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
// From the port of Grachten Racer (https://github.com/NL-Retro-Decomps/grachtenracer), changed for this game.
#ifndef PORT_ENHANCED_H
#define PORT_ENHANCED_H

// A race can look as in 2000, or enhanced: then the picture can differ in the ways below. The cars and the rules are
// the same either way. The choices are in window.ini, next to the players.

enum EnhancedView
{
    VIEW_ORIGINAL,
    VIEW_TWICE,
    VIEW_FOUR_TIMES,
    VIEW_COUNT
};

enum EnhancedEdges
{
    EDGES_ORIGINAL,
    EDGES_SMOOTH,   // of shapes
    EDGES_SMOOTHER, // also in textures that are partly see-through, such as trees
    EDGES_COUNT
};

struct Enhanced
{
    bool m_isOn;   // the picture has the size of the window, and the choices below count
    bool m_isWide; // it goes on beside the 4 by 3 of the original
    int m_view;    // how much of the road is drawn
    int m_edges;
    bool m_isSharp; // the textures, where they are seen at an angle
};

Enhanced PortLoadEnhanced();
void PortSaveEnhanced(const Enhanced& choices);

// From one look to the other, in a race.
void PortSwitchEnhanced();

// What to draw now. Without a window nothing is enhanced, unless a test gives the size of one.
const Enhanced& PortGetEnhanced();
void PortUseEnhanced(const Enhanced& choices); // for tests

// How a picture of the game lies in the pixels of the graphics card.
struct PictureShape
{
    int m_width, m_height; // all of it, in pixels
    int m_left, m_middle;  // where the 4 by 3 of the game starts, and its width
    bool m_hasSamples;     // four in every pixel

    bool operator==(const PictureShape& other) const;
};

// As the game asks for it: each pixel is one of the game.
PictureShape PortGetPlainShape(int width, int height);

// For a picture of width by height that is shown in a window of this size. 0 for no window.
PictureShape PortGetShape(int width, int height, int windowWidth, int windowHeight, const Enhanced& choices);

// How far the picture that is being drawn goes on at each side, in widths of the 4 by 3 part.
float PortGetSideSpace();
void PortSetSideSpace(float space);

// How many parts of the road are drawn, where the original draws count. A short road has no more than all.
int PortGetVisibleChunks(int count, int all);

// Before a part of the instruments is drawn: those at the right go to the right edge of the picture. x is from -1 to 1
// in the 4 by 3 part; 0 for what is not at an edge.
void PortPlaceInstrument(float x);

// How far to the right everything is drawn now, in the same measure.
float PortGetShift();

#endif
