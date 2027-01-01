// The log of the script runtime. The original has no path of this file; its name and all the names
// in it are ours.
#include <fstream>

#include "log.h"
#include "stream.h"

// GLOBAL: SPEL 0x0059b3f8
std::ostream* g_scriptLog;

// The start-up function of this file sets up std::codecvt, so the original used a file stream here. This function is a
// guess: nothing calls it, so it leaves no code of its own.
inline std::ostream* OpenScriptLog(const char* path)
{
    return new std::ofstream(path);
}

// FUNCTION: SPEL 0x004a3c00
void LogScript(const char* format, ...)
{
    WriteScriptLog(FormatArguments(&format));
}

// FUNCTION: SPEL 0x004a3c30
void WriteScriptLog(std::string text)
{
    if (g_scriptLog)
    {
        *g_scriptLog << text.c_str();
        *g_scriptLog << std::flush;
    }
}

// SYNTHETIC: SPEL 0x004a3d10
// $CRT_CPP_Initializer
