// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
// The settings files, as Windows reads and writes them.
#include <ctype.h>
#include <fstream>
#include <iterator>
#include <map>
#include <stdlib.h>
#include <windows.h>

#include "files.h"

static std::string Trim(const std::string& text)
{
    size_t first = text.find_first_not_of(" \t\r");
    if (first == std::string::npos)
        return "";
    return text.substr(first, text.find_last_not_of(" \t\r") - first + 1);
}

static std::string ReadWhole(const std::filesystem::path& path)
{
    std::ifstream file(path, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
}

// The files that were read, by the name that the game gives them. It asks for thousands of settings when it loads a stage,
// one at a time. Never deleted, like the folders in files.cpp.
static std::map<std::string, std::string>& g_files = *new std::map<std::string, std::string>;

static const std::string& GetFile(const char* path)
{
    auto found = g_files.find(path);
    if (found == g_files.end())
        found = g_files.emplace(path, ReadWhole(PortFindFile(path))).first;
    return found->second;
}

void PortForgetSettings()
{
    g_files.clear();
}

struct Place
{
    size_t m_sectionEnd; // after the last line of the section with something on it; npos when it isn't there
    size_t m_line;       // where the line of the key starts; npos when it isn't there
    size_t m_lineEnd;    // after that line
    std::string m_value;
};

static Place FindKey(const std::string& text, const char* section, const char* key)
{
    Place place = {std::string::npos, std::string::npos, std::string::npos, ""};
    bool isInside = false;
    for (size_t start = 0; start < text.size();)
    {
        size_t end = text.find('\n', start);
        end = end == std::string::npos ? text.size() : end + 1;
        std::string line = text.substr(start, end - start);
        if (line.back() == '\n')
            line.pop_back();
        line = Trim(line);
        if (!line.empty() && line[0] == '[')
        {
            // Only the first section with the name counts.
            if (isInside)
                break;
            std::string name = Trim(line.substr(1, line.find(']') - 1));
            isInside = !_stricmp(name.c_str(), section);
            if (isInside)
                place.m_sectionEnd = end;
        }
        else if (isInside && !line.empty())
        {
            place.m_sectionEnd = end;
            size_t equals = line.find('=');
            if (line[0] != ';' && equals != std::string::npos &&
                !_stricmp(Trim(line.substr(0, equals)).c_str(), key))
            {
                place.m_line = start;
                place.m_lineEnd = end;
                place.m_value = Trim(line.substr(equals + 1));
                break;
            }
        }
        start = end;
    }
    std::string& value = place.m_value;
    if (value.size() > 1 && (value[0] == '"' || value[0] == '\'') && value.back() == value[0])
        value = value.substr(1, value.size() - 2);
    return place;
}

DWORD GetPrivateProfileStringA(LPCSTR section, LPCSTR key, LPCSTR value, LPSTR text, DWORD size, LPCSTR path)
{
    Place place = FindKey(GetFile(path), section, key);
    std::string result = place.m_line == std::string::npos ? value : place.m_value;
    if (!size)
        return 0;
    result = result.substr(0, size - 1);
    strcpy(text, result.c_str());
    return result.size();
}

UINT GetPrivateProfileIntA(LPCSTR section, LPCSTR key, int value, LPCSTR path)
{
    Place place = FindKey(GetFile(path), section, key);
    return place.m_line == std::string::npos ? value : strtol(place.m_value.c_str(), NULL, 10);
}

BOOL WritePrivateProfileStringA(LPCSTR section, LPCSTR key, LPCSTR value, LPCSTR path)
{
    std::string text = GetFile(path);
    std::string line = std::string(key) + "=" + value + "\r\n";
    Place place = FindKey(text, section, key);
    if (place.m_line != std::string::npos)
        text.replace(place.m_line, place.m_lineEnd - place.m_line, line);
    else
    {
        size_t at = place.m_sectionEnd;
        if (at == std::string::npos)
        {
            line = "[" + std::string(section) + "]\r\n" + line;
            at = text.size();
        }
        if (at > 0 && text[at - 1] != '\n')
            line = "\r\n" + line;
        text.insert(at, line);
    }
    std::filesystem::path real = PortPathToWrite(path);
    if (real.empty())
        return FALSE;
    std::ofstream file(real, std::ios::binary);
    file << text;
    file.close();
    return !file.fail();
}
