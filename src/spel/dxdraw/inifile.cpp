// Reading and writing INI files. Original file: C:\libraries\dxdraw\Inifile.cpp.
// The function names come from the messages, the variable names are ours.
//
// FatalError gets the path and the line of the original source, so they are written out here.
#include <direct.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

#include "initlib.h"

const int MAX_ARGUMENTS = 100;
const int ARGUMENT_SIZE = 200;

// GLOBAL: SPEL 0x0050b984
static char g_source[] = "C:\\libraries\\dxdraw\\Inifile.cpp";

// The default for a missing text. Nothing here writes to it; its size is unknown.
// GLOBAL: SPEL 0x00563a50
char g_noText[4];

// GLOBAL: SPEL 0x0058b4c0
char g_iniArguments[MAX_ARGUMENTS][ARGUMENT_SIZE];

// GLOBAL: SPEL 0x005902e0
char g_iniPath[280];

// GLOBAL: SPEL 0x0059040c
int g_iniPathSet;

// GLOBAL: SPEL 0x00590410
int g_iniArgumentCount;

// The file is in the current folder. Its name has at most 15 characters.
// FUNCTION: SPEL 0x00492d50
void set_ini_filename(const char* name)
{
    if (strlen(name) == 0 || strlen(name) > 15)
        FatalError("(set_ini_filename) %s(%d) : filename has incorrect lenght.", g_source, 64);

    _getcwd(g_iniPath, sizeof(g_iniPath));
    if (g_iniPath[strlen(g_iniPath) - 1] != '\\')
        strcat(g_iniPath, "\\");
    strcat(g_iniPath, name);
    g_iniPathSet = 1;
}

// FUNCTION: SPEL 0x00492e20
void write_ini_string_setting(const char* section, const char* key, const char* value)
{
    if (!g_iniPathSet)
        FatalError("(write_ini_string_setting) %s(%d) : No ini file set, use set_ini_filename .", g_source, 116);
    WritePrivateProfileStringA(section, key, value, g_iniPath);
}

// FUNCTION: SPEL 0x00492e60
void write_ini_value_setting(const char* section, const char* key, int value)
{
    char text[36];

    if (!g_iniPathSet)
        FatalError("(write_ini_value_setting) %s(%d) : No ini file set, use set_ini_filename .", g_source, 140);
    _itoa(value, text, 10);
    WritePrivateProfileStringA(section, key, text, g_iniPath);
}

// FUNCTION: SPEL 0x00492ec0
int read_ini_value_setting(const char* section, const char* key)
{
    if (!g_iniPathSet)
        FatalError("(read_ini_value_setting) %s(%d) : No ini file set, use set_ini_filename .", g_source, 164);
    return GetPrivateProfileIntA(section, key, 0, g_iniPath);
}

// Without the key, the result is an empty text.
// FUNCTION: SPEL 0x00492f00
void read_ini_string_setting(const char* section, const char* key, char* text, int size)
{
    if (!g_iniPathSet)
        FatalError("(read_ini_string_setting) %s(%d) : No ini file set, use set_ini_filename .", g_source, 186);
    GetPrivateProfileStringA(section, key, g_noText, text, size, g_iniPath);
}

// FUNCTION: SPEL 0x004930b0
int get_ini_argument_value(int index)
{
    if (index < 0 || index > g_iniArgumentCount)
        FatalError("(get_ini_argument_value) %s(%d) : index is invalid (%d) (max.%d).", g_source, 271, index,
                   g_iniArgumentCount);
    return atoi(g_iniArguments[index]);
}

// The message names the function above: a copy that was not changed. The name is ours.
// FUNCTION: SPEL 0x00493100
void get_ini_argument_string(int index, char* text, int size)
{
    if (index < 0 || index > g_iniArgumentCount)
        FatalError("(get_ini_argument_value) %s(%d) : index is invalid (%d) (max.%d).", g_source, 291, index,
                   g_iniArgumentCount);
    strncpy(text, g_iniArguments[index], size);
}
