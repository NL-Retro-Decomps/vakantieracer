// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
#ifndef PORT_PORT_H
#define PORT_PORT_H

#include <functional>
#include <string>

// What the parts of the port have to tell each other.

// Stops the game after this many pictures, for tests. With 0 it goes on.
void PortSetFrameLimit(int count);

// Saves the last of those pictures in this file, a BMP.
void PortSetScreenshot(const std::string& path);

// The size of the window in pixels. Gives false when there is none, unless a test has set a size.
bool PortGetWindowSize(int& width, int& height);
void PortSetWindowSize(int width, int height);

// Draws without a window and plays without being heard, for tests.
void PortHideWindow();

// Holds a key the whole race, by its name in SDL ("Up"), for tests. False when there is no such key.
bool PortHoldKey(const std::string& name);

// DirectDraw calls this when the game shows a picture. Gives the file to save this one in, or NULL.
const char* PortCountFrame();

// Pixels are red, green, blue and alpha, a byte each.
void PortSavePicture(const char* path, int width, int height, const unsigned char* pixels);

// Plays on without being heard, as DirectSound does when another window is in front.
void PortMuteSound(bool isMuted);

// Opens the window, when that didn't happen yet. False when there can be no picture.
bool PortOpenWindow();

// Closes the window and the sound.
void PortCloseWindow();

// Whether the player wants to stop: the window has been closed.
bool PortIsClosing();

// What the player does in the menu. The race asks for the keys with PortGetKeys and as Windows has them.
struct PortInput
{
    enum Kind
    {
        MOUSE_MOVE,
        MOUSE_DOWN,
        MOUSE_UP,
        MOUSE_WHEEL,
        KEY,
        TEXT
    };

    Kind m_kind;
    int m_x, m_y;       // of the mouse, in a picture of 800 by 600
    int m_steps;        // of the wheel, up is more than 0
    int m_key;          // its number in Windows
    bool m_isShift;     // the shift key is down too
    std::string m_text; // in UTF-8
};

// Gives the next thing. False when there is no more.
bool PortTakeInput(PortInput& input);

// Asks for text too, for a name.
void PortWantText(bool isWanted);

// The keys for DirectInput: 256 bytes, by DIK code, 0x80 for a key that is down.
void PortGetKeys(unsigned char* keys);

// Gives the random numbers this start instead of the time, so that a race goes the same again.
void PortFixSeed(unsigned int seed);

// The random numbers themselves, as the C library of Visual C++ 6.0 makes them.
void PortSeedRandom(unsigned int seed);
int PortRandom();

// Tells the player about something that can't go on.
void PortShowError(const std::string& text);

// The time since the start, in millionths of a second.
long long PortGetMicroseconds();

// Calls step until it gives false, and then end. In a browser it comes back at once, as that calls a program for each
// picture, and after end it calls what PortSetExit got: there is no way back to what came before.
void PortRunLoop(std::function<bool()> step, std::function<void()> end);
void PortSetExit(std::function<void()> exit);

// Only in a browser: from now on calls isOver in place of the step of PortRunLoop, until it gives true. Then it calls
// next and goes on with the steps.
void PortWaitFor(std::function<bool()> isOver, std::function<void()> next);

#endif
