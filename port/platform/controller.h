// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
#ifndef PORT_CONTROLLER_H
#define PORT_CONTROLLER_H

// Gamepads, joysticks and steering wheels, as the one joystick that the game knows.

const int STICK_END = 32767;

struct StickState
{
    int m_x = 0; // from -STICK_END, left, to STICK_END, right
    int m_y = 0; // from -STICK_END, forward or gas, to STICK_END, back or brake
    bool m_buttons[4] = {};
};

// isPad: the player chose "Gamepad" in the menu. The game then takes the gas from the third button. Otherwise it takes
// it from m_y, and the third button is the handbrake.
StickState PortReadStick(bool isPad);

#endif
