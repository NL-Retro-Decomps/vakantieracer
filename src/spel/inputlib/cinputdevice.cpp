// What the keyboard, the mouse and the joysticks have in common. Original file:
// InputLib\prog\CInputDevice.cpp. The names of the functions are ours.
#include <iostream>

// GLOBAL: SPEL 0x0059b435
// _Ios_init

// GLOBAL: SPEL 0x0059b434
// _Wios_init

#include <string.h>

#include "cinputdevice.h"

// The messages have the path and the line of the original source, so they are written out here.
#define SOURCE "D:\\Work\\InputLib\\prog\\CInputDevice.cpp"

// FUNCTION: SPEL 0x004b79c0
CInputDevice::CInputDevice()
{
    m_activeCount = 0;
    m_isActive = true;
    SetGradual(false);
}

// SYNTHETIC: SPEL 0x004b7a60
// CInputDevice::`scalar deleting destructor'

// FUNCTION: SPEL 0x004b7a80
CInputDevice::~CInputDevice()
{
}

// A bug of the original: the message does not get the name of the command.
// FUNCTION: SPEL 0x004b7b20
void CInputDevice::SetValue(const std::string& name, float value)
{
    if (m_activeCount < 0 || m_activeCount >= MAX_ACTIVE_COMMANDS)
        THROW_INPUT(SOURCE, 56,
                    FormatString("Illegal index m_NrCommands. Buffer overflow?"
                                 "m_NrCommands: %d, max: %d",
                                 m_activeCount, MAX_ACTIVE_COMMANDS));

    int index = FindCommand(name);
    if (index == -1)
        THROW_INPUT(SOURCE, 63,
                    FormatString("Trying to add a command that does not exist in this device!\n",
                                 "Command: %s", name.c_str()));

    m_commands[index].m_value = value;
    m_activeCommands[m_activeCount] = index;
    m_activeCount++;
}

// The value goes to 0 or 1, at once or in steps.
// FUNCTION: SPEL 0x004b7cb0
float CInputDevice::SetPressed(const std::string& name, bool isPressed)
{
    if (m_activeCount < 0 || m_activeCount >= MAX_ACTIVE_COMMANDS)
        THROW_INPUT(SOURCE, 98,
                    FormatString("Illegal index m_NrCommands. Buffer overflow?"
                                 "m_NrCommands: %d, max: %d",
                                 m_activeCount, MAX_ACTIVE_COMMANDS));

    int index = FindCommand(name);
    if (index == -1)
        THROW_INPUT(SOURCE, 105,
                    FormatString("Trying to add a command that does not exist in this device!\n",
                                 "Command: %s", name.c_str()));

    CInputCommand& command = m_commands[index];
    float value = command.m_previousValue;
    if (!command.m_isGradual)
    {
        value = isPressed ? 1.0f : 0.0f;
    }
    else
    {
        if (isPressed)
            value += command.m_attackRate;
        else
            value -= command.m_releaseRate;
        if (value < 0.0f)
            value = 0.0f;
        else if (value > 1.0f)
            value = 1.0f;
    }
    command.m_value = value;
    if (value > 0.0f)
    {
        m_activeCommands[m_activeCount] = index;
        m_activeCount++;
    }
    return value;
}

// FUNCTION: SPEL 0x004b7ea0
int CInputDevice::FindCommand(const std::string& name)
{
    int count = m_commands.Count();
    for (int i = 0; i < count; i++)
    {
        if (!strcmpi(name.c_str(), m_commands[i].m_name.c_str()))
            return i;
    }
    return -1;
}

// FUNCTION: SPEL 0x004b7f10
void CInputDevice::AddCommand(const std::string& name)
{
    CInputCommand command;
    command.m_name = name;
    m_commands.Add(command);
}

// FUNCTION: SPEL 0x004b80a0
bool CInputDevice::Init(HINSTANCE instance, HWND window, int number)
{
    return true;
}

// FUNCTION: SPEL 0x004b80c0
void CInputDevice::Update()
{
    int count = m_commands.Count();
    for (int i = 0; i < count; i++)
        m_commands[i].m_previousValue = m_commands[i].GetValue();
}

// FUNCTION: SPEL 0x004b80f0
float CInputDevice::GetPreviousValue(int command)
{
    int count = m_commands.Count();
    for (int i = 0; i < count; i++)
    {
        if (m_commands[i].GetID() == command)
            return m_commands[i].m_previousValue;
    }
    return 0.0f;
}

// FUNCTION: SPEL 0x004b8150
void CInputDevice::SetGradual(bool isGradual)
{
    int count = m_commands.Count();
    for (int i = 0; i < count; i++)
        m_commands[i].m_isGradual = isGradual;
}

// VTABLE: SPEL 0x004e14f0
// class Container<CInputCommand>

// The code of the templates and of the compiler.
// TEMPLATE: SPEL 0x004b8180
// ??1?$Container@VCInputCommand@@@@QAE@XZ

// TEMPLATE: SPEL 0x004b81e0
// ?Count@?$Container@VCInputCommand@@@@UAEHXZ

// TEMPLATE: SPEL 0x004b8210
// ?Last@?$Container@VCInputCommand@@@@UAEAAVCInputCommand@@XZ

// TEMPLATE: SPEL 0x004b8230
// ?Clear@?$Container@VCInputCommand@@@@UAEXXZ

// TEMPLATE: SPEL 0x004b82a0
// ?insert@?$vector@VCInputCommand@@V?$allocator@VCInputCommand@@@std@@@std@@QAEXPAVCInputCommand@@IABV3@@Z

// TEMPLATE: SPEL 0x004b8660
// ?_Construct@std@@YAXPAVCInputCommand@@ABV2@@Z

// SYNTHETIC: SPEL 0x004b8800
// ??4CInputCommand@@QAEAAV0@ABV0@@Z
