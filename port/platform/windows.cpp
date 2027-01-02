// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
// The functions of Windows and of Microsoft's C library that have nothing to do with the window.
#include <ctype.h>
#include <io.h>
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>
#include <windows.h>

#include "files.h"
#include "port.h"

// Like Windows it stops at once, without the destructors of global objects.
void ExitProcess(UINT code)
{
    fflush(NULL);
    _exit(code);
}

// The game writes these two in its log, which players send to each other.
BOOL GetComputerName(LPSTR name, DWORD* size)
{
    *size = snprintf(name, *size, "COMPUTER");
    return TRUE;
}

BOOL GetUserName(LPSTR name, DWORD* size)
{
    *size = snprintf(name, *size, "player") + 1;
    return TRUE;
}

UINT GetDriveType(LPCSTR root)
{
    switch (root[0])
    {
    case 'C':
        return DRIVE_FIXED;
    case 'D':
        return DRIVE_CDROM;
    default:
        return DRIVE_NO_ROOT_DIR;
    }
}

void GetSystemInfo(SYSTEM_INFO* info)
{
    info->dwNumberOfProcessors = 1;
    info->dwProcessorType = PROCESSOR_INTEL_PENTIUM;
}

int GetSystemMetrics(int index)
{
    switch (index)
    {
    case SM_CXSCREEN:
        return 640;
    case SM_CYSCREEN:
        return 480;
    case SM_MOUSEPRESENT:
        return 1;
    default:
        return 0;
    }
}

void GlobalMemoryStatus(MEMORYSTATUS* status)
{
    *status = {};
    status->dwLength = sizeof(*status);
    status->dwTotalPhys = status->dwAvailPhys = 512 << 20;
}

// Memory of Windows knows its size.
static const size_t MEMORY_HEADER = 16;

HLOCAL LocalAlloc(UINT, UINT size)
{
    char* memory = (char*) calloc(1, size + MEMORY_HEADER);
    if (!memory)
        return NULL;
    *(UINT*) memory = size;
    return memory + MEMORY_HEADER;
}

HLOCAL LocalFree(HLOCAL memory)
{
    if (memory)
        free((char*) memory - MEMORY_HEADER);
    return NULL;
}

HLOCAL LocalReAlloc(HLOCAL memory, UINT size, UINT)
{
    char* old = (char*) memory - MEMORY_HEADER;
    UINT oldSize = *(UINT*) old;
    char* result = (char*) realloc(old, size + MEMORY_HEADER);
    if (!result)
        return NULL;
    if (size > oldSize)
        memset(result + MEMORY_HEADER + oldSize, 0, size - oldSize);
    *(UINT*) result = size;
    return result + MEMORY_HEADER;
}

void OutputDebugString(LPCSTR text)
{
    fputs(text, stderr);
}

// The random numbers of Visual C++. The game divides them by their highest value, 32767.
static unsigned int g_randomSeed = 1;

static bool g_isSeedFixed = false;

void PortFixSeed(unsigned int seed)
{
    g_randomSeed = seed;
    g_isSeedFixed = true;
}

// The game gives the time.
void PortSeedRandom(unsigned int seed)
{
    if (!g_isSeedFixed)
        g_randomSeed = seed;
}

int PortRandom()
{
    g_randomSeed = g_randomSeed * 214013 + 2531011;
    return g_randomSeed >> 16 & 0x7fff;
}

int _access(const char* path, int)
{
    return PortFindFile(path).empty() ? -1 : 0;
}

// The folder of the game, as files.h has it.
char* _getcwd(char* path, int size)
{
    snprintf(path, size, "C:\\");
    return path;
}

long filelength(int file)
{
    struct stat status;
    return fstat(file, &status) ? -1 : status.st_size;
}

// The game only looks for one file at a time, by its name.
long _findfirst(const char* pattern, _finddata_t* file)
{
    std::filesystem::path path = PortFindFile(pattern);
#ifdef _WIN32
    struct _stat status;
    if (path.empty() || _wstat(path.c_str(), &status))
#else
    struct stat status;
    if (path.empty() || stat(path.c_str(), &status))
#endif
        return -1;
    *file = {};
    file->attrib = _A_ARCH;
    file->time_create = file->time_write = status.st_mtime;
    file->time_access = status.st_atime;
    file->size = status.st_size;
    snprintf(file->name, sizeof(file->name), "%s", path.filename().u8string().c_str());
    return 1;
}

int _findnext(long, _finddata_t*)
{
    return -1;
}

int _findclose(long search)
{
    return search == -1 ? -1 : 0;
}

#ifndef _WIN32 // there the C library is Microsoft's
char* _itoa(int value, char* text, int base)
{
    if (base == 10)
    {
        sprintf(text, "%d", value);
        return text;
    }
    std::string digits;
    unsigned int rest = value;
    do
        digits.insert(digits.begin(), "0123456789abcdefghijklmnopqrstuvwxyz"[rest % base]);
    while (rest /= base);
    return strcpy(text, digits.c_str());
}

// Only the first letter of the drive counts.
void _makepath(char* path, const char* drive, const char* folder, const char* name, const char* extension)
{
    std::string result;
    if (drive && *drive)
        result = std::string(1, *drive) + ":";
    if (folder && *folder)
    {
        result += folder;
        if (result.back() != '\\' && result.back() != '/')
            result += '\\';
    }
    if (name)
        result += name;
    if (extension && *extension)
    {
        if (*extension != '.')
            result += '.';
        result += extension;
    }
    strcpy(path, result.c_str());
}

void _splitpath(const char* path, char* drive, char* folder, char* name, char* extension)
{
    std::string rest = path;
    std::string letter;
    if (rest.size() > 1 && rest[1] == ':')
    {
        letter = rest.substr(0, 2);
        rest = rest.substr(2);
    }
    size_t slash = rest.find_last_of("\\/");
    size_t start = slash == std::string::npos ? 0 : slash + 1;
    size_t dot = rest.rfind('.');
    if (dot == std::string::npos || dot < start)
        dot = rest.size();
    if (drive)
        strcpy(drive, letter.c_str());
    if (folder)
        strcpy(folder, rest.substr(0, start).c_str());
    if (name)
        strcpy(name, rest.substr(start, dot - start).c_str());
    if (extension)
        strcpy(extension, rest.substr(dot).c_str());
}

int _stricmp(const char* a, const char* b)
{
    return strcasecmp(a, b);
}

int _strnicmp(const char* a, const char* b, size_t count)
{
    return strncasecmp(a, b, count);
}

char* _strupr(char* text)
{
    for (char* letter = text; *letter; letter++)
        *letter = toupper((unsigned char) *letter);
    return text;
}

// Microsoft's gives -1 when the text doesn't fit, and then it has no 0 at the end.
int _vsnprintf(char* text, size_t size, const char* format, va_list arguments)
{
    va_list again;
    va_copy(again, arguments);
    int length = vsnprintf(NULL, 0, format, again);
    va_end(again);
    if (length < 0)
        return -1;
    std::vector<char> whole(length + 1);
    vsnprintf(whole.data(), whole.size(), format, arguments);
    memcpy(text, whole.data(), __min(size, whole.size()));
    return (size_t) length > size ? -1 : length;
}

int _snprintf(char* text, size_t size, const char* format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    int length = _vsnprintf(text, size, format, arguments);
    va_end(arguments);
    return length;
}
#endif

// At most 1024 characters.
int wsprintf(LPSTR text, LPCSTR format, ...)
{
    va_list arguments;
    va_start(arguments, format);
    int length = vsnprintf(NULL, 0, format, arguments);
    va_end(arguments);
    va_start(arguments, format);
    vsnprintf(text, __min(length + 1, 1025), format, arguments);
    va_end(arguments);
    return __min(length, 1024);
}
