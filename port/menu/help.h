// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
#ifndef MENU_HELP_H
#define MENU_HELP_H

#include "controls.h"

namespace menu
{

// The help: VRacer.hlp. The original lets Windows show it in a window of its own; here it comes in front of the menu.

// Shows the page with this number, until the player closes the help.
void ShowHelp(int context);

// Lets the help button of a form show the page that belongs to the form. Without the file the button doesn't work.
void ConnectHelp(Form& form);

// Whether there is a help file that can be read.
bool HasHelp();

} // namespace menu

#endif
