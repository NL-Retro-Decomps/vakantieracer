// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
#ifndef PORT_PORT_H
#define PORT_PORT_H

// What the parts of the port have to tell each other.

// Stops the game after this many pictures, for tests. With 0 it goes on.
void PortSetFrameLimit(int count);

// DirectDraw calls this when the game shows a picture.
void PortCountFrame();

// Gives the random numbers this start instead of the time, so that a race goes the same again.
void PortFixSeed(unsigned int seed);

// The time since the start, in millionths of a second.
long long PortGetMicroseconds();

#endif
