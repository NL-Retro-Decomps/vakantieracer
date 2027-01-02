// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
#ifndef PORT_IO_H
#define PORT_IO_H

// Looking for files, in Microsoft's C library.

#include <time.h>
#include <windows.h>

#define _A_RDONLY 0x01
#define _A_HIDDEN 0x02
#define _A_SYSTEM 0x04
#define _A_ARCH 0x20

struct _finddata_t
{
    unsigned attrib;
    time_t time_create;
    time_t time_access;
    time_t time_write;
    DWORD size;
    char name[260];
};

long _findfirst(const char* pattern, _finddata_t* file);
int _findnext(long search, _finddata_t* file);
int _findclose(long search);
long filelength(int file);
#ifdef _WIN32
extern "C" int _chsize(int file, long size); // for <unistd.h>
#endif

#endif
