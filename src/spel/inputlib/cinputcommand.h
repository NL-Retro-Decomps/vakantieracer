// A key, a button or an axis. Original files: CInputCommand.cpp and .h (the paths are in the
// messages). The class name CInputCommand is original; the other names are ours.
#ifndef CINPUTCOMMAND_H
#define CINPUTCOMMAND_H

#include <string>

#include "cinputexception.h"

class CInputCommand
{
public:
    CInputCommand(); // 0x004b4bb0

    float GetValue() { return m_value; }
    int GetID();                                                        // 0x004b4bf0
    void SetRates(float attackRate, float releaseRate, bool isGradual); // 0x004b4c70

    std::string m_name;
    int m_id; // its place in the list of the manager, -1 until it is set
    float m_previousValue;
    float m_value;
    // For each update CInputDevice::SetPressed adds the attack rate when the key is down, and
    // subtracts the release rate when it is not.
    float m_attackRate;
    float m_releaseRate;
    bool m_isGradual; // without it the value is 0 or 1 at once
};

// A command and the device it belongs to.
class InputCommandRef
{
public:
    InputCommandRef(); // 0x004b4c90

    int m_device;
    CInputCommand* m_command;
};

#endif
