// What is released at the end of the game. The functions lie between gm_clock.cpp and Gm_ini.cpp in a file of their
// own. The name of the file is a guess that keeps this place. The names are ours.
#include <iostream>

// GLOBAL: SPEL 0x0054b8f1
// _Ios_init

// GLOBAL: SPEL 0x0054b8f0
// _Wios_init

#include "../dxdraw/initlib.h"
#include "../engine/obj_dmg.h"
#include "car_parts.h"
#include "car_snd.h"
#include "controls.h"
#include "gfx_main.h"
#include "gm_config.h"
#include "overlay.h"
#include "raceconsole.h"
#include "settings.h"

extern EngineSound g_engineSound; // 0x0054cf48

void CloseRacers();           // 0x0040f990
void CloseGameCars();         // 0x004198f0
void DeleteActions();         // 0x00429c20
void CloseFlag();             // 0x0042ce60
void CloseSkidMarks();        // 0x00431b30
void CloseSky();              // 0x00432120
void WriteResults();          // 0x004375f0
void ExitSound();             // 0x0043c900
void DeleteParticleSystems(); // 0x00446f90
void FreePaths();             // 0x0044d120
void ExitAnimations();        // 0x004505f0
void ReleaseObjects();        // 0x00476b70

// FUNCTION: SPEL 0x004358c0
void ReleaseAnimations()
{
    Log("release_anim_config\n");
    ExitAnimations();
}

// Releases what the race used.
// FUNCTION: SPEL 0x004358e0
void CloseGame()
{
    CloseRacers();
    DeleteParticleSystems();
    g_engineSound.Stop();
    ExitSound();
    WriteResults();
    DeleteDamages();
    ReleaseAnimations();
    FreeAnims();
    CloseFlag();
    CloseSkidMarks();
    FreePaths();
    CloseGameCars();
    DeleteActions();
    if (!g_background)
        CloseSky();
    g_configFiles.Clear();
    RaceConsole::Destroy();
    GetControls()->Shutdown();
    g_overlay.Exit();
    GetConnectedTypes()->Close();
    ReleaseObjects();
}

// SYNTHETIC: SPEL 0x00435970
// $CRT_CPP_Initializer
