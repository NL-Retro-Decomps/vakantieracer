// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
// Starts the game.
#include <filesystem>
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <windows.h>

#include "platform/files.h"
#include "platform/port.h"

int WinMain(HINSTANCE instance, HINSTANCE previous, LPSTR commandLine, int show);

static int ShowUsage(int code)
{
    printf("vakantieracer --game FOLDER [--cd FOLDER] [--save FOLDER] [--frames COUNT] [--seed NUMBER]\n"
           "              [--screenshot FILE] [--hold KEY] [--hidden]\n"
           "  --game    the folder of the installed game\n"
           "  --cd      the contents of the CD, when it is not in this computer\n"
           "  --save    where the game writes (normally ~/.local/share/vakantieracer/save)\n"
           "  --frames  stop after this many pictures\n"
           "  --seed    the start of the random numbers, instead of the time\n"
           "  --screenshot  save the last picture of --frames as a BMP\n"
           "  --hold    hold this key the whole race, for example Up\n"
           "  --hidden  draw without a window\n"
           "\n"
           "Based on the Vakantie Racer decompilation by NL Retro Decomps\n"
           "https://github.com/NL-Retro-Decomps/vakantieracer\n"
           "Free software under the GNU GPL, version 3 or later, without any warranty.\n");
    return code;
}

static std::string GetSaveFolder()
{
    const char* data = getenv("XDG_DATA_HOME");
    const char* home = getenv("HOME");
    std::string folder = data && *data ? data : std::string(home ? home : ".") + "/.local/share";
    return folder + "/vakantieracer/save";
}

int main(int count, char** arguments)
{
    std::string game;
    std::string save = GetSaveFolder();
    for (int i = 1; i < count; i++)
    {
        std::string name = arguments[i];
        if (name == "--help")
            return ShowUsage(0);
        if (name == "--hidden")
        {
            PortHideWindow();
            continue;
        }
        if (i + 1 == count)
            return ShowUsage(2);
        std::string value = arguments[++i];
        if (name == "--game")
            game = value;
        else if (name == "--cd")
            PortSetCdFolder(value);
        else if (name == "--save")
            save = value;
        else if (name == "--frames")
            PortSetFrameLimit(atoi(value.c_str()));
        else if (name == "--screenshot")
            PortSetScreenshot(value);
        else if (name == "--hold" && PortHoldKey(value))
            continue;
        else if (name == "--seed")
            PortFixSeed(strtoul(value.c_str(), NULL, 10));
        else
            return ShowUsage(2);
    }
    if (game.empty())
        return ShowUsage(2);
    if (!PortHasGame(game))
    {
        fprintf(stderr, "Vakantie Racer is not in %s\n", game.c_str());
        return 1;
    }
    std::error_code error;
    std::filesystem::create_directories(save, error);
    if (error)
    {
        fprintf(stderr, "Can't make the folder %s: %s\n", save.c_str(), error.message().c_str());
        return 1;
    }
    PortSetGameFolder(game);
    PortSetSaveFolder(save);
    char commandLine[] = "";
    int code = WinMain(NULL, NULL, commandLine, 1);
    PortCloseWindow();
    return code;
}
