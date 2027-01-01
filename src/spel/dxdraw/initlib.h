// Messages and the screen. Defined in initlib.cpp, from Davilex's dxdraw library; the names are ours.
#ifndef INITLIB_H
#define INITLIB_H

// Shows the message and stops the program.
// It does return for the compiler: code after a call is in the program.
void FatalError(const char* format, ...); // 0x00491620

// Writes a line to the log file, when logging is on.
void Log(const char* format, ...); // 0x00491470

// The text of an error from DirectDraw.
const char* GetDirectDrawError(int error); // 0x004918d0

struct IDirectDraw;
struct IDirectDrawSurface;
extern IDirectDraw* g_directDraw;          // 0x0058b454
extern IDirectDrawSurface* g_bufferScreen; // 0x0058b458

extern int g_screenWidth;  // 0x0050a9c8
extern int g_screenHeight; // 0x0050a9cc
extern int g_screenBits;   // 0x0050a9d0

// The color that is not drawn: its number in the palette, and the color itself.
extern int g_transparentIndex; // 0x0050ab70
extern int g_transparentColor; // 0x0058b4b8

const int DISPLAY_MODE_COUNT = 20;

struct DisplayMode
{
    int m_width;
    int m_height;
    int m_bits;
    int m_cannotLockFront;
    int m_isAvailable;
};

extern DisplayMode g_displayModes[DISPLAY_MODE_COUNT]; // 0x0050a9e0

#endif
