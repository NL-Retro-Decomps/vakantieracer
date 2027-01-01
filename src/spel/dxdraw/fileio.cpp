// Reading files, also from an archive with many files in it. Original file: C:\libraries\dxdraw\Fileio.cpp.
// The names are ours.
//
// The messages get the path and the line of the original source, so they are written out here.
#include <io.h>
#include <stdio.h>
#include <string.h>
#include <windows.h>

#include "initlib.h"

#define SOURCE "C:\\libraries\\dxdraw\\Fileio.cpp"

struct ArchiveFile
{
    char m_name[20];
    int m_offset;
    int m_size;
};

// Where the open file ends in the archive.
// GLOBAL: SPEL 0x00590414
int g_fileEnd = 0;

// GLOBAL: SPEL 0x00590418
FILE* g_archiveList = 0;

// GLOBAL: SPEL 0x0059041c
FILE* g_archive = 0;

// GLOBAL: SPEL 0x00590420
int g_archiveFileCount = 0;

// GLOBAL: SPEL 0x00590424
ArchiveFile* g_archiveFiles = 0;

// Where the open file starts in the archive.
// GLOBAL: SPEL 0x00590428
int g_fileStart = 0;

// GLOBAL: SPEL 0x0059042c
int g_archiveIsOpen = 0;

// With 1, files are not looked for in the archive.
// GLOBAL: SPEL 0x00590430
int g_ignoreArchive = 0;

// The list has the number of files, and the name and the place of each. The size of a file follows from
// where the next one starts.
// FUNCTION: SPEL 0x004931a0
int OpenArchive(const char* listPath, const char* archivePath)
{
    short count;
    char name[20];
    int offset;
    int i;
    if (g_archiveIsOpen)
    {
        Log(" %s(%d) : warning : double call to init_fileio potential error.\n", SOURCE, 48);
        return 0;
    }
    g_archiveList = fopen(listPath, "rb");
    if (!g_archiveList)
    {
        FatalError("%s(%d) : could not open <%s>", SOURCE, 55, listPath);
        return 1000;
    }
    fread(&count, sizeof(count), 1, g_archiveList);
    if (count <= 0)
    {
        FatalError("%s(%d) : could not open <%s>", SOURCE, 66, listPath);
        return 1001;
    }
    g_archiveFileCount = count;
    g_archiveFiles = (ArchiveFile*)LocalAlloc(LPTR, g_archiveFileCount * sizeof(ArchiveFile));
    if (!g_archiveFiles)
    {
        FatalError(" %s(%d) : error not enough memory to allocate a file list\n", SOURCE, 78);
        return 2000;
    }
    for (i = 0; i < g_archiveFileCount; i++)
    {
        fread(name, sizeof(name), 1, g_archiveList);
        fread(&offset, 1, sizeof(offset), g_archiveList);
        strcpy(g_archiveFiles[i].m_name, name);
        g_archiveFiles[i].m_offset = offset;
        if (ferror(g_archiveList))
        {
            FatalError(" %s(%d) : error while reading file list\n", SOURCE, 93);
            return 1001;
        }
    }
    fclose(g_archiveList);
    g_archive = fopen(archivePath, "rb");
    if (!g_archive)
    {
        FatalError("%s(%d) : could not open <%s>", SOURCE, 103, archivePath);
        return 1000;
    }
    g_fileEnd = filelength(fileno(g_archive));
    // STRING: SPEL 0x0050bc2c
    Log("\376 %s\n", archivePath);
    Log(" %-*.*s %-*.*s\n", 20, 20, "Bestand", 10, 10, "Grootte");
    Log("%-*.*s\n", 33, 33,
        "------------------------------------------------");
    for (i = 0; i < g_archiveFileCount - 1; i++)
    {
        g_archiveFiles[i].m_size = g_archiveFiles[i + 1].m_offset - g_archiveFiles[i].m_offset;
        Log(" %-*.*s %-*d\n", 20, 20, g_archiveFiles[i].m_name, 10, g_archiveFiles[i].m_size);
    }
    g_archiveFiles[i].m_size = g_fileEnd - g_archiveFiles[i].m_offset;
    Log(" %-*.*s %-*d\n", 20, 20, g_archiveFiles[i].m_name, 10, g_archiveFiles[i].m_size);
    Log("%-*.*s\n", 33, 33,
        "------------------------------------------------");
    g_archiveIsOpen = 1;
    return 0;
}

// SEEK_CUR counts from the start of the file, not from the current position.
// FUNCTION: SPEL 0x00493470
int SeekFile(FILE* file, int offset, int origin)
{
    if (!file)
        FatalError("%s(%d) : null ptr assignment !", SOURCE, 175);
    if (!g_archiveIsOpen)
        return fseek(file, offset, origin);
    if (fileno(file) != fileno(g_archive))
        return fseek(file, offset, origin);
    switch (origin)
    {
    case SEEK_SET:
        if (g_fileStart + offset > g_fileEnd || g_fileStart + offset < g_fileStart)
        {
            FatalError("%s(%d) : fseeking past end or begin of file!", SOURCE, 197);
            return 1001;
        }
        return fseek(g_archive, g_fileStart + offset, SEEK_SET);
    case SEEK_CUR:
        return fseek(g_archive, offset + g_fileStart, SEEK_SET);
    case SEEK_END:
        if (g_fileEnd + offset > g_fileEnd)
        {
            FatalError("%s(%d) : fseeking past end file! (%d,%d,%d)", SOURCE, 205, g_fileStart, g_fileEnd, offset);
            return 1001;
        }
        return fseek(g_archive, g_fileEnd + offset, SEEK_SET);
    default:
        FatalError("%s(%d) : illegal fseek cmd.\n", SOURCE, 212);
        return 1001;
    }
}

// A file that is not in the archive is opened from the disk.
// FUNCTION: SPEL 0x004935d0
FILE* OpenFileForReading(const char* name)
{
    FILE* file;
    int i;
    if (!g_archiveIsOpen || g_ignoreArchive == 1)
    {
        file = fopen(name, "rb");
        if (!file)
        {
            Log(" %s(%d)  : file open failed [%s]\n", SOURCE, 279, name);
            return 0;
        }
        Log(" %s(%d)  : file open succeeded [%s]\n", SOURCE, 284, name);
        return file;
    }
    for (i = 0; i < g_archiveFileCount; i++)
    {
        if (!_strcmpi(g_archiveFiles[i].m_name, name))
        {
            g_fileStart = g_archiveFiles[i].m_offset;
            g_fileEnd = g_archiveFiles[i].m_size + g_fileStart;
            break;
        }
    }
    short count = g_archiveFileCount;
    if (i == count)
    {
        file = fopen(name, "rb");
        if (!file)
        {
            Log(" %s(%d)  : file open failed [%s]\n", SOURCE, 331, name);
            return 0;
        }
        Log(" %s(%d)  : file open succeeded [%s]\n", SOURCE, 336, name);
        return file;
    }
    Log(" %s(%d)  : file open succeeded [%s] %d/%d pos %d %d %d\n", SOURCE, 342, name, i, count, g_fileStart,
        fileno(g_archive), fseek(g_archive, g_fileStart, SEEK_SET));
    return g_archive;
}

// The archive itself stays open.
// FUNCTION: SPEL 0x00493740
void CloseFile(FILE* file)
{
    if (!file)
    {
        FatalError("%s(%d) : null ptr assignment !", SOURCE, 358);
        return;
    }
    if (!g_archiveIsOpen)
    {
        Log(" %s(%d)  : file close\n", SOURCE, 364);
        fclose(file);
        return;
    }
    if (fileno(file) == fileno(g_archive))
    {
        if (!g_archiveIsOpen)
            FatalError(" %s(%d) : unopened resource file access!", SOURCE, 371);
        return;
    }
    fclose(file);
}

// FUNCTION: SPEL 0x004937e0
int FileExists(const char* name)
{
    FILE* file;
    int i;
    if (!g_archiveIsOpen || g_ignoreArchive == 1)
    {
        file = fopen(name, "rb");
        if (!file)
            return 0;
        fclose(file);
        return 1;
    }
    for (i = 0; i < g_archiveFileCount; i++)
    {
        if (!_strcmpi(g_archiveFiles[i].m_name, name))
            return 1;
    }
    file = fopen(name, "rb");
    if (!file)
        return 0;
    fclose(file);
    return 1;
}

// FUNCTION: SPEL 0x00493870
void CloseArchive()
{
    if (g_archiveIsOpen)
    {
        if (LocalFree(g_archiveFiles))
        {
            FatalError(" %s(%d) : failure to free file list\n", SOURCE, 441);
            return;
        }
        fclose(g_archive);
        g_archiveIsOpen = 0;
    }
}
