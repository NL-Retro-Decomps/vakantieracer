// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
#include "controller.h"

#include <SDL3/SDL.h>
#include <windows.h>

#include "port.h"

// The buttons of the game's joystick, from 0.
enum
{
    TURBO = 0,
    HORN = 1,
    PAD_GAS = 2,
    PAD_HANDBRAKE = 3,
    STICK_HANDBRAKE = 2
};

static SDL_Gamepad* g_gamepad;
static SDL_Joystick* g_joystick; // also set for a gamepad

// Which axis of a joystick or wheel is what; below 0 for none.
static int g_steerAxis, g_gasAxis, g_brakeAxis;

static bool IsGamepad(SDL_JoystickID id)
{
#ifdef __EMSCRIPTEN__
    // In a browser SDL calls everything a gamepad.
    SDL_JoystickType type = SDL_GetJoystickTypeForID(id);
    if (type == SDL_JOYSTICK_TYPE_WHEEL || type == SDL_JOYSTICK_TYPE_FLIGHT_STICK)
        return false;
#endif
    return SDL_IsGamepad(id);
}

// "Gamepad" in the menu wants a gamepad, the others rather a wheel or a joystick. But one of another kind is better
// than none.
static int Rate(SDL_JoystickID id, bool isPad)
{
    if (IsGamepad(id))
        return isPad ? 4 : 1;
    SDL_JoystickType type = SDL_GetJoystickTypeForID(id);
    return type == SDL_JOYSTICK_TYPE_WHEEL ? 3 : 2;
}

static void Open(bool isPad)
{
    if (g_joystick && SDL_JoystickConnected(g_joystick))
        return;
    if (g_gamepad)
        SDL_CloseGamepad(g_gamepad);
    else if (g_joystick)
        SDL_CloseJoystick(g_joystick);
    g_gamepad = NULL;
    g_joystick = NULL;
    if (!SDL_WasInit(SDL_INIT_GAMEPAD) && !SDL_InitSubSystem(SDL_INIT_GAMEPAD))
        return;

    int count = 0;
    SDL_JoystickID* ids = SDL_GetJoysticks(&count);
    SDL_JoystickID best = 0;
    for (int i = 0; i < count; i++)
        if (!best || Rate(ids[i], isPad) > Rate(best, isPad))
            best = ids[i];
    SDL_free(ids);
    if (!best)
        return;
    if (IsGamepad(best))
        g_gamepad = SDL_OpenGamepad(best);
    g_joystick = g_gamepad ? SDL_GetGamepadJoystick(g_gamepad) : SDL_OpenJoystick(best);
    if (!g_joystick)
        return;
    printf("Controller: %s\n", SDL_GetJoystickName(g_joystick));
    // This differs between wheels. The player can say so in controller.ini, in the folder with the settings.
    bool isWheel = SDL_GetJoystickType(g_joystick) == SDL_JOYSTICK_TYPE_WHEEL;
    g_steerAxis = GetPrivateProfileIntA("AXES", "STEER", 0, "controller.ini");
    g_gasAxis = GetPrivateProfileIntA("AXES", "GAS", isWheel ? 2 : -1, "controller.ini");
    g_brakeAxis = GetPrivateProfileIntA("AXES", "BRAKE", isWheel ? 3 : -1, "controller.ini");
}

static int Limit(int value)
{
    return SDL_clamp(value, -STICK_END, STICK_END);
}

// A stick that nobody touches is seldom exactly in the middle.
static int LeaveMiddle(int value, int middle)
{
    value = Limit(value);
    if (abs(value) <= middle)
        return 0;
    int rest = (abs(value) - middle) * STICK_END / (STICK_END - middle);
    return value < 0 ? -rest : rest;
}

static int Strongest(int a, int b)
{
    return abs(a) > abs(b) ? a : b;
}

static StickState ReadGamepad(bool isPad)
{
    // What Microsoft advises for its own gamepads. With "Gamepad" the game itself does nothing before the stick is
    // halfway.
    const int MIDDLE = isPad ? 0 : 7849;
    const int PRESSED = STICK_END / 4;
    auto axis = [](SDL_GamepadAxis name) { return (int) SDL_GetGamepadAxis(g_gamepad, name); };
    auto isDown = [](SDL_GamepadButton name) { return SDL_GetGamepadButton(g_gamepad, name); };
    StickState state;
    int cross = isDown(SDL_GAMEPAD_BUTTON_DPAD_RIGHT) - isDown(SDL_GAMEPAD_BUTTON_DPAD_LEFT);
    state.m_x = Strongest(LeaveMiddle(axis(SDL_GAMEPAD_AXIS_LEFTX), MIDDLE), cross * STICK_END);
    int gas = axis(SDL_GAMEPAD_AXIS_RIGHT_TRIGGER);
    int brake = axis(SDL_GAMEPAD_AXIS_LEFT_TRIGGER);
    if (isDown(SDL_GAMEPAD_BUTTON_SOUTH) || isDown(SDL_GAMEPAD_BUTTON_DPAD_UP))
        gas = STICK_END;
    if (isDown(SDL_GAMEPAD_BUTTON_EAST) || isDown(SDL_GAMEPAD_BUTTON_DPAD_DOWN))
        brake = STICK_END;
    state.m_y = Limit(brake - gas);
    state.m_buttons[TURBO] = isDown(SDL_GAMEPAD_BUTTON_WEST);
    state.m_buttons[HORN] = isDown(SDL_GAMEPAD_BUTTON_NORTH);
    bool isHandbrake = isDown(SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER) || isDown(SDL_GAMEPAD_BUTTON_LEFT_SHOULDER);
    state.m_buttons[isPad ? PAD_HANDBRAKE : STICK_HANDBRAKE] = isHandbrake;
    if (isPad)
        state.m_buttons[PAD_GAS] = gas > PRESSED;
    return state;
}

// How far a pedal is down. Some wheels have the highest number for a pedal that is up, others the lowest, so it counts
// from where the pedal was at first.
static int ReadPedal(int axis)
{
    Sint16 start;
    if (!SDL_GetJoystickAxisInitialState(g_joystick, axis, &start))
        return 0;
    int distance = abs(SDL_GetJoystickAxis(g_joystick, axis) - start);
    return Limit(abs(start) > STICK_END / 2 ? distance / 2 : distance);
}

static StickState ReadJoystick(bool isPad)
{
    const int MIDDLE = STICK_END / 20;
    bool hasPedals = g_gasAxis >= 0 && g_brakeAxis >= 0;
    StickState state;
    state.m_x = LeaveMiddle(SDL_GetJoystickAxis(g_joystick, g_steerAxis), hasPedals ? 0 : MIDDLE);
    if (hasPedals)
        state.m_y = Limit(ReadPedal(g_brakeAxis) - ReadPedal(g_gasAxis));
    else
        state.m_y = LeaveMiddle(SDL_GetJoystickAxis(g_joystick, 1), MIDDLE);
    if (SDL_GetNumJoystickHats(g_joystick) > 0)
    {
        Uint8 hat = SDL_GetJoystickHat(g_joystick, 0);
        int x = !!(hat & SDL_HAT_RIGHT) - !!(hat & SDL_HAT_LEFT);
        int y = !!(hat & SDL_HAT_DOWN) - !!(hat & SDL_HAT_UP);
        state.m_x = Strongest(state.m_x, x * STICK_END);
        state.m_y = Strongest(state.m_y, y * STICK_END);
    }
    for (int i = 0; i < 4; i++)
        state.m_buttons[i] = SDL_GetJoystickButton(g_joystick, i);
    if (isPad)
        state.m_buttons[PAD_GAS] = state.m_buttons[PAD_GAS] || state.m_y < -STICK_END / 2;
    return state;
}

// With nothing connected the normal keys work, so that a race can always be driven. The original doesn't start then.
static StickState ReadKeyboard(bool isPad)
{
    auto isDown = [](int key) { return GetAsyncKeyState(key) < 0; };
    StickState state;
    state.m_x = (isDown(VK_RIGHT) - isDown(VK_LEFT)) * STICK_END;
    state.m_y = (isDown(VK_DOWN) - isDown(VK_UP)) * STICK_END;
    state.m_buttons[TURBO] = isDown(VK_CONTROL);
    state.m_buttons[HORN] = isDown(VK_SPACE);
    state.m_buttons[isPad ? PAD_HANDBRAKE : STICK_HANDBRAKE] = isDown(VK_MENU);
    if (isPad)
        state.m_buttons[PAD_GAS] = isDown(VK_UP);
    return state;
}

StickState PortReadStick(bool isPad)
{
    Open(isPad);
    return g_gamepad ? ReadGamepad(isPad) : g_joystick ? ReadJoystick(isPad) : ReadKeyboard(isPad);
}
