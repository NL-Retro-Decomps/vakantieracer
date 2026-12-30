// Text for messages. The name is ours. The function lies between Ovl_WaitScreen.cpp and csndsrc.cpp;
// that it belongs to DaviSupportLib is a guess, because FactoryManager.hpp uses it.
#ifndef FORMAT_H
#define FORMAT_H

#include <string>

// Formats into a buffer of 1024 characters.
std::string FormatString(const char* format, ...); // 0x004709e0

#endif
