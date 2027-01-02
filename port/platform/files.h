// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 The Grachten Racer decomp contributors
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
// From the port of Grachten Racer (https://github.com/NL-Retro-Decomps/grachtenracer), changed for this game.
#ifndef PORT_FILES_H
#define PORT_FILES_H

#include <filesystem>
#include <stdio.h>
#include <string>

// The game's files. To the game its own folder is C:\, whatever folder it is really in, and every other drive is the
// CD. The names work with either slash and in any case, as on Windows.
void PortSetGameFolder(const std::string& folder);

// A folder with the contents of the CD. Without it the port looks on the discs of this computer. A file of the CD that
// is nowhere else may also be in the game's folder itself.
void PortSetCdFolder(const std::string& folder);

// What the game writes goes here, so that the player's own copy of the game stays as it is. Reading looks here first.
void PortSetSaveFolder(const std::string& folder);

// The real path of a file of the game, or an empty string if there is none.
std::filesystem::path PortFindFile(const char* path);

// The real path for a file of the game to write. An empty string if there is no folder for it.
std::filesystem::path PortPathToWrite(const char* path);

// Settings files are kept in memory. This makes the port read them again.
void PortForgetSettings();

// fopen for a file of the game.
FILE* PortOpenFile(const char* path, const char* mode);

// Whether the installed game is in this folder.
bool PortHasGame(const std::string& folder);

#endif
