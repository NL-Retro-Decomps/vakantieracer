// Original file: InputLib\prog\CInputCommand.cpp. The names of the functions are ours.
//
// An exception gets the path and the line of the original source, so they are written out here.
#include <iostream>

// GLOBAL: SPEL 0x0059b425
// _Ios_init

// GLOBAL: SPEL 0x0059b424
// _Wios_init

#include "cinputcommand.h"
#include "cinputexception.h"

#define SOURCE "D:\\Work\\InputLib\\prog\\CInputCommand.cpp"

// GLOBAL: SPEL 0x004e1498
const float DEFAULT_ATTACK_RATE = 0.1f;

// GLOBAL: SPEL 0x004e149c
const float DEFAULT_RELEASE_RATE = 0.1f;

// FUNCTION: SPEL 0x004b4bb0
CInputCommand::CInputCommand()
{
    m_id = -1;
    m_previousValue = m_value = 0.0f;
    m_attackRate = DEFAULT_ATTACK_RATE;
    m_releaseRate = DEFAULT_RELEASE_RATE;
    m_isGradual = false;
}

// FUNCTION: SPEL 0x004b4bf0
int CInputCommand::GetID()
{
    if (m_id == -1) {
        throw CInputException(FormatString("Input exception in: %s (%d)\n", SOURCE, 41) +
                              "Trying to get an uninitted command ID!");
    }
    return m_id;
}

// FUNCTION: SPEL 0x004b4c70
void CInputCommand::SetRates(float attackRate, float releaseRate, bool isGradual)
{
    m_attackRate = attackRate;
    m_releaseRate = releaseRate;
    m_isGradual = isGradual;
}

// FUNCTION: SPEL 0x004b4c90
InputCommandRef::InputCommandRef()
{
    m_command = 0;
}
