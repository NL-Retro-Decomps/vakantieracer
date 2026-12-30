// What the keyboard, the mouse and the joysticks have in common. Original file: CInputDevice.cpp.
// The names of the functions and members are ours.
#ifndef CINPUTDEVICE_H
#define CINPUTDEVICE_H

#include <string>
#include <windows.h>

#include "../davisupportlib/container.h"
#include "cinputcommand.h"

const int MAX_ACTIVE_COMMANDS = 32;

// VTABLE: SPEL 0x004e14d8
class CInputDevice
{
public:
    CInputDevice(); // 0x004b79c0

    virtual ~CInputDevice();                                        // 0x004b7a80
    virtual bool Init(HINSTANCE instance, HWND window, int number); // 0x004b80a0
    virtual void Release();                                         // 0x004b80b0
    virtual void Update() = 0;                                      // 0x004b80c0
    virtual float GetValue(int command) = 0;
    virtual float GetPreviousValue(int command); // 0x004b80f0

    void SetValue(const std::string& name, float value);       // 0x004b7b20
    float SetPressed(const std::string& name, bool isPressed); // 0x004b7cb0
    int FindCommand(const std::string& name);                  // 0x004b7ea0
    void AddCommand(const std::string& name);                  // 0x004b7f10
    void SetGradual(bool isGradual);                           // 0x004b8150

    Container<CInputCommand> m_commands;
    int m_activeCommands[MAX_ACTIVE_COMMANDS]; // the ones that got a value or are pressed
    int m_activeCount;
    std::string m_name;
    bool m_isActive;
};

#endif
