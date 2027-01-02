// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
// Starts the game: the menu, then the race that the player chose, then the menu again with the results, as VRacer.exe
// does. Each of them is a program of its own in the original. Here they are the same program, started once for each:
// the race counts on everything being new.
#define SDL_MAIN_HANDLED
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <filesystem>
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <vector>
#include <windows.h>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

#include "menu/menu.h"
#include "platform/files.h"
#include "platform/port.h"

#ifdef _WIN32
// Of the real Windows. Its header has the same names as compat/linux, which the port uses on Windows too.
extern "C" __attribute__((stdcall, dllimport)) int AttachConsole(unsigned long process);
extern "C" __attribute__((stdcall, dllimport)) unsigned long GetFileType(void* file);
extern "C" __attribute__((stdcall, dllimport)) unsigned long GetModuleFileNameW(void* module, wchar_t* name,
                                                                                unsigned long size);
extern "C" __attribute__((stdcall, dllimport)) void* GetStdHandle(unsigned long which);
#endif

int WinMain(HINSTANCE instance, HINSTANCE previous, LPSTR commandLine, int show);

#ifdef _WIN32
#define SAVE_FOLDER "%%APPDATA%%\\vakantieracer\\save"
#else
#define SAVE_FOLDER "~/.local/share/vakantieracer/save"
#endif

static int ShowUsage(int code)
{
    printf("vakantieracer [--game FOLDER] [--cd FOLDER] [--save FOLDER] [--only PART] [--seed NUMBER]\n"
           "              [--hidden] [--frames COUNT] [--screenshot FILE] [--hold KEY] [--size SIZE]\n"
           "  --game    the folder of the installed game (normally the one of this program)\n"
           "  --cd      the contents of the CD, when it is not in this computer\n"
           "  --save    where the game writes (normally " SAVE_FOLDER ")\n"
           "  --only    one part of the game: menu, results (the menu after a race) or race\n"
           "  --seed    the start of the random numbers, instead of the time\n"
           "The others are for tests, and start only a race:\n"
           "  --hidden  draw without a window\n"
           "  --frames  stop after this many pictures\n"
           "  --screenshot  save the last picture of --frames as a BMP\n"
           "  --hold    hold this key the whole race, for example Up\n"
           "  --size    with --hidden: draw as in a window of this size, for example 1920x1080\n"
           "\n"
           "Based on the Vakantie Racer decompilation by NL Retro Decomps\n"
           "https://github.com/NL-Retro-Decomps/vakantieracer\n"
           "Free software under the GNU GPL, version 3 or later, without any warranty.\n");
    return code;
}

static std::string GetSaveFolder()
{
#ifdef _WIN32
    const char* data = SDL_GetEnvironmentVariable(SDL_GetEnvironment(), "APPDATA");
    return std::string(data && *data ? data : ".") + "\\vakantieracer\\save";
#else
    const char* data = getenv("XDG_DATA_HOME");
    const char* home = getenv("HOME");
    std::string folder = data && *data ? data : std::string(home ? home : ".") + "/.local/share";
    return folder + "/vakantieracer/save";
#endif
}

// Where this program is, with its name. All names of files are in UTF-8, as those of SDL are.
static std::string GetProgram()
{
#ifdef _WIN32
    const unsigned long SIZE = 4096;
    static wchar_t name[SIZE];
    unsigned long length = GetModuleFileNameW(NULL, name, SIZE);
    return length < SIZE ? std::filesystem::path(name).u8string() : "";
#else
    std::error_code error;
    return std::filesystem::read_symlink("/proc/self/exe", error).string();
#endif
}

#ifdef _WIN32
// Windows gives a program without a console window nowhere to print. Started from a console, without its output going
// to a file, it prints there.
static void UseConsoleOfCaller()
{
    const unsigned long OUTPUT = -11, PARENT = -1, UNKNOWN = 0;
    if (GetFileType(GetStdHandle(OUTPUT)) == UNKNOWN && AttachConsole(PARENT))
    {
        freopen("CONOUT$", "w", stdout);
        freopen("CONOUT$", "w", stderr);
    }
}
#endif

// How a part of the game ends, for the program that started it.
enum
{
    EXIT_RACE = 40, // the number in the original for a race that was chosen
    EXIT_CLOSED     // the player closed the window
};

static int g_exitCode;

static void EndPart()
{
    PortCloseWindow();
#ifdef __EMSCRIPTEN__
    emscripten_force_exit(g_exitCode); // web/game.js starts the next part
#endif
}

static int RunPart(const std::string& part)
{
    PortSetExit(EndPart);
    if (part == "race")
    {
        char commandLine[] = "";
        g_exitCode = WinMain(NULL, NULL, commandLine, 1);
        if (PortIsClosing())
            g_exitCode = EXIT_CLOSED;
    }
    else
    {
        menu::RunMenu(part == "menu", [](menu::MenuEnd end) {
            g_exitCode = end == menu::MENU_RACE ? EXIT_RACE : end == menu::MENU_STOP ? 0 : 1;
        });
    }
#ifndef __EMSCRIPTEN__ // there it has only begun
    EndPart();
#endif
    return g_exitCode;
}

// Starts this program again for one part, and waits until it is over.
static int StartPart(int count, char** arguments, const char* part)
{
    std::string program = GetProgram();
    std::vector<const char*> list(arguments, arguments + count);
    if (!program.empty())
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

static int Main(int count, char** arguments)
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
        isTest = isTest || name == "--frames" || name == "--screenshot" || name == "--hold" ||
            name == "--size";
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
        else if (name == "--size" && value.find('x') != std::string::npos)
            PortSetWindowSize(atoi(value.c_str()), atoi(value.c_str() + value.find('x') + 1));
        else if (name == "--seed")
            PortFixSeed(strtoul(value.c_str(), NULL, 10));
        else
            return ShowUsage(2);
    }
    if (game.empty())
        game = std::filesystem::u8path(GetProgram()).parent_path().u8string();
    if (!PortHasGame(game))
    {
        std::string text = "Vakantie Racer is not in this folder:\n" + game +
                           "\n\nPut this program in the folder where the game is installed, or name that folder: "
                           "--game FOLDER";
        fprintf(stderr, "%s\n", text.c_str());
#ifdef _WIN32
        // Who opens the program from its folder doesn't see that line.
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Vakantie Racer", text.c_str(), NULL);
#endif
        return 1;
    }
    std::error_code error;
    std::filesystem::create_directories(std::filesystem::u8path(save), error);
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

int main(int count, char** arguments)
{
#ifdef _WIN32
    UseConsoleOfCaller();
    // The ones that main gets are in the old character set. SDL asks Windows for them again.
    count = 0;
    arguments = NULL;
#endif
    return SDL_RunApp(count, arguments, Main, NULL);
}
