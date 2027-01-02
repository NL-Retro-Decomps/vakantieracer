// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
#ifndef MENU_POPUPS_H
#define MENU_POPUPS_H

#include "screen.h"

namespace menu
{

// Each asks the player something. They come back at once: what they change, changes when the player says OK.

// Shows which keys do what, when the player wants to see that before a race. Goes on with next, unless the player goes
// back.
void ShowStartInfo(std::function<void()> next);

// These change the settings when the player says OK.
void AskKeys(Controls& controls);
// With the joystick or the wheel.
void AskSense(Controls& controls);
void AskDisplay(Settings& settings, std::function<void()> next); // next: only after a change

} // namespace menu

#endif
