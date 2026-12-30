// The errors of the input library. Original file: probably CInputException.cpp, by the start-up
// functions that surround it.
#include <iostream>

// GLOBAL: SPEL 0x0059b421
// _Ios_init

// GLOBAL: SPEL 0x0059b420
// _Wios_init

#include "cinputexception.h"

// FUNCTION: SPEL 0x004b4980
CInputException::CInputException(const std::string& message)
{
    m_message = message;
}
