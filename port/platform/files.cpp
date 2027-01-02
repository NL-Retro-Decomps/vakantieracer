// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 The Grachten Racer decomp contributors
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
// From the port of Grachten Racer (https://github.com/NL-Retro-Decomps/grachtenracer), changed for this game.
#include "files.h"

#include <ctype.h>
#include <filesystem>
#include <vector>

#ifdef __linux__
#include <mntent.h>
#endif

namespace fs = std::filesystem;

// These are never deleted: the game still writes its log when its global objects go away at the end.
static fs::path& g_gameFolder = *new fs::path;
static fs::path& g_cdFolder = *new fs::path;
static fs::path& g_saveFolder = *new fs::path;

void PortSetGameFolder(const std::string& folder)
{
    g_gameFolder = folder;
}

void PortSetCdFolder(const std::string& folder)
{
    g_cdFolder = folder;
}

void PortSetSaveFolder(const std::string& folder)
{
    g_saveFolder = folder;
}

static bool SameName(const std::string& a, const std::string& b)
{
    if (a.size() != b.size())
        return false;
    for (size_t i = 0; i < a.size(); i++)
        if (tolower((unsigned char) a[i]) != tolower((unsigned char) b[i]))
            return false;
    return true;
}

// The entry of a folder with this name: spelled the same, or else in another case.
static bool FindEntry(fs::path& folder, const std::string& name)
{
    std::error_code error;
    if (fs::exists(folder / name, error))
    {
        folder /= name;
        return true;
    }
    for (fs::directory_iterator it(folder, error), end; !error && it != end; it.increment(error))
    {
        if (SameName(it->path().filename().string(), name))
        {
            folder = it->path();
            return true;
        }
    }
    return false;
}

struct GamePath
{
    bool m_isOnCd;
    std::vector<std::string> m_names;
};

static GamePath SplitPath(const char* path)
{
    GamePath result = {false, {}};
    if (isalpha((unsigned char) path[0]) && path[1] == ':')
    {
        result.m_isOnCd = toupper((unsigned char) path[0]) != 'C';
        path += 2;
    }
    std::string name;
    for (;; path++)
    {
        if (*path && *path != '/' && *path != '\\')
        {
            name += *path;
            continue;
        }
        if (!name.empty() && name != ".")
            result.m_names.push_back(name);
        name.clear();
        if (!*path)
            return result;
    }
}

// Follows the names from a folder. False when a part of it isn't there; isNew lets that be the last part.
static bool Follow(const fs::path& folder, const std::vector<std::string>& names, bool isNew, fs::path& result)
{
    if (folder.empty() || names.empty())
        return false;
    result = folder;
    for (size_t i = 0; i < names.size(); i++)
    {
        // No name in the game's data leaves its folder.
        if (names[i] == "..")
            return false;
        if (!FindEntry(result, names[i]))
        {
            if (!isNew || i + 1 != names.size())
                return false;
            result /= names[i];
        }
    }
    return true;
}

static std::vector<fs::path> GetCds()
{
    std::vector<fs::path> folders;
    if (!g_cdFolder.empty())
    {
        folders.push_back(g_cdFolder);
        return folders;
    }
#ifdef __linux__
    if (FILE* mounts = setmntent("/proc/self/mounts", "r"))
    {
        while (mntent* mount = getmntent(mounts))
        {
            std::string type = mount->mnt_type;
            if (type == "iso9660" || type == "udf" || type == "fuse.fuseiso")
                folders.push_back(mount->mnt_dir);
        }
        endmntent(mounts);
    }
#endif
    return folders;
}

std::string PortFindFile(const char* path)
{
    GamePath wanted = SplitPath(path);
    fs::path result;
    if (wanted.m_isOnCd)
    {
        for (const fs::path& folder : GetCds())
            if (Follow(folder, wanted.m_names, false, result))
                return result.string();
        if (wanted.m_names.size() > 1)
            wanted.m_names = {wanted.m_names.back()};
    }
    if (Follow(g_saveFolder, wanted.m_names, false, result) || Follow(g_gameFolder, wanted.m_names, false, result))
        return result.string();
    // The CD has the files of the menu in a folder of their own; the game installs them next to the others.
    wanted.m_names.insert(wanted.m_names.begin(), "MenuData");
    return Follow(g_gameFolder, wanted.m_names, false, result) ? result.string() : "";
}

std::string PortPathToWrite(const char* path)
{
    GamePath wanted = SplitPath(path);
    fs::path result;
    if (wanted.m_isOnCd || !Follow(g_saveFolder, wanted.m_names, true, result))
        return "";
    // The game can write a settings file as any other file too.
    std::string name = wanted.m_names.back();
    if (name.size() > 4 && SameName(name.substr(name.size() - 4), ".ini"))
        PortForgetSettings();
    return result.string();
}

FILE* PortOpenFile(const char* path, const char* mode)
{
    std::string real = mode[0] == 'r' ? PortFindFile(path) : PortPathToWrite(path);
    return real.empty() ? NULL : fopen(real.c_str(), mode);
}

bool PortHasGame(const std::string& folder)
{
    fs::path settings = folder;
    fs::path pictures = folder;
    return FindEntry(settings, "raser.ini") && FindEntry(pictures, "rcs.ind");
}
