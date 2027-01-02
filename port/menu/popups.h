// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
#ifndef MENU_POPUPS_H
#define MENU_POPUPS_H

#include "screen.h"

namespace menu
{

// Each asks the player something, and is over when the function returns.

// Shows which keys do what, when the player wants to see that before a race. False when the player goes back.
bool ShowStartInfo();

// These change the settings when the player says OK.
void AskKeys(Controls& controls);
// With the joystick or the wheel.
void AskSense(Controls& controls);
bool AskDisplay(Settings& settings);

} // namespace menu

#endif
