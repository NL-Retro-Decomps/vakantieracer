// Drawing on the screens, without what lies outside them. Defined in Clipblit.cpp of Davilex's dxdraw library; the
// names are ours.
#ifndef CLIPBLIT_H
#define CLIPBLIT_H

struct IDirectDrawSurface;

enum DrawFlags
{
    DRAW_CLIPPED = 1,     // not outside the limits that are set
    DRAW_FROM_CORNER = 2, // x and y are the place of the left upper corner, not that of m_originX and m_originY
    DRAW_OPAQUE = 4,      // DrawImage: with the color that is not drawn otherwise
    DRAW_TRANSPARENT = 8  // copying: without that color
};

void SetOnEvenColumns(int onEvenColumns);                     // 0x00497570: where characters are drawn
void SetClipLimits(int left, int top, int right, int bottom); // 0x00497580

// The screens are those of surface.h.
void CopyScreen(int source, int destination, int left, int top, int right, int bottom, int flags); // 0x00497630
void DrawImage(int screen, int image, int x, int y, int flags);                                    // 0x00497cb0

// A character of the font that is used now, for ascii.cpp.
void DrawCharacter(int screen, int character, int x, int y, int flags); // 0x004982e0

// The part of the first rectangle goes to the second.
void StretchScreen(int source, int destination, int left, int top, int right, int bottom, int toLeft, int toTop,
                   int toRight, int toBottom, int flags); // 0x00497910
void CopySurface(IDirectDrawSurface* source, IDirectDrawSurface* destination, int left, int top, int right, int bottom,
                 int toLeft, int toTop, int toRight, int toBottom, int flags); // 0x004986b0
int StretchSurface(IDirectDrawSurface* source, IDirectDrawSurface* destination); // 0x00498910

#endif
