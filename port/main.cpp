// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
// Starts the game: the menu, then the race that the player chose, then the menu again with the results, as VRacer.exe
// does. Each of them is a program of its own in the original. Here they are the same program, started once for each:
// the race counts on everything being new.
#include <SDL3/SDL.h>
#include <filesystem>
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <vector>
#include <windows.h>

#include "menu/menu.h"
#include "platform/files.h"
#include "platform/port.h"

int WinMain(HINSTANCE instance, HINSTANCE previous, LPSTR commandLine, int show);

static int ShowUsage(int code)
{
    printf("vakantieracer --game FOLDER [--cd FOLDER] [--save FOLDER] [--only PART] [--seed NUMBER]\n"
           "              [--hidden] [--frames COUNT] [--screenshot FILE] [--hold KEY]\n"
           "  --game    the folder of the installed game\n"
           "  --cd      the contents of the CD, when it is not in this computer\n"
           "  --save    where the game writes (normally ~/.local/share/vakantieracer/save)\n"
           "  --only    one part of the game: menu, results (the menu after a race) or race\n"
           "  --seed    the start of the random numbers, instead of the time\n"
           "The others are for tests, and start only a race:\n"
           "  --hidden  draw without a window\n"
           "  --frames  stop after this many pictures\n"
           "  --screenshot  save the last picture of --frames as a BMP\n"
           "  --hold    hold this key the whole race, for example Up\n"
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

// How a part of the game ends, for the program that started it.
enum
{
    EXIT_RACE = 40, // the number in the original for a race that was chosen
    EXIT_CLOSED     // the player closed the window
};

static int RunPart(const std::string& part)
{
    if (part == "race")
    {
        char commandLine[] = "";
        int code = WinMain(NULL, NULL, commandLine, 1);
        bool isClosing = PortIsClosing();
        PortCloseWindow();
        return isClosing ? EXIT_CLOSED : code;
    }
    menu::MenuEnd end = menu::RunMenu(part == "menu");
    PortCloseWindow();
    return end == menu::MENU_RACE ? EXIT_RACE : end == menu::MENU_STOP ? 0 : 1;
}

// Starts this program again for one part, and waits until it is over.
static int StartPart(int count, char** arguments, const char* part)
{
    std::error_code error;
    std::string program = std::filesystem::read_symlink("/proc/self/exe", error).string();
    std::vector<const char*> list(arguments, arguments + count);
    if (!error)
        list[0] = program.c_str();
    list.insert(list.end(), {"--only", part, NULL});
    SDL_Process* process = SDL_CreateProcess(list.data(), false);
    int code = 1;
    if (!process || !SDL_WaitProcess(process, true, &code))
        fprintf(stderr, "Can't start the %s: %s\n", part, SDL_GetError());
    SDL_DestroyProcess(process);
    return code;
}

static int RunAll(int count, char** arguments)
{
    for (const char* menu = "menu";; menu = "results")
    {
        int code = StartPart(count, arguments, menu);
        if (code != EXIT_RACE)
            return code;
        code = StartPart(count, arguments, "race");
        if (code == EXIT_CLOSED)
            return 0;
        // The menu comes back in any case, as in the original.
        if (code)
            fprintf(stderr, "The race stopped with an error (%d)\n", code);
    }
}

int main(int count, char** arguments)
{
    std::string part;
    bool isTest = false;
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
            isTest = true;
            continue;
        }
        if (i + 1 == count)
            return ShowUsage(2);
        std::string value = arguments[++i];
        isTest = isTest || name == "--frames" || name == "--screenshot" || name == "--hold";
        if (name == "--game")
            game = value;
        else if (name == "--cd")
            PortSetCdFolder(value);
        else if (name == "--save")
            save = value;
        else if (name == "--only" && (value == "menu" || value == "results" || value == "race"))
            part = value;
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
    if (part.empty() && !isTest)
        return RunAll(count, arguments);
    return RunPart(part.empty() ? "race" : part);
}
