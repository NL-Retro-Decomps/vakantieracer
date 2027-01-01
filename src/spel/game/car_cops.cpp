// The police cars that have their siren on. Original file: RED\Game\prog\Car_cops.cpp. The names
// are ours.
//
// FatalError gets the path and the line of the original source, so they are written out here.
#include <iostream>

// GLOBAL: SPEL 0x00516d99
// _Ios_init

// GLOBAL: SPEL 0x00516d98
// _Wios_init

#include <windows.h>
#include <string>

#include "../dxdraw/initlib.h"
#include "../engine/ifc_main.h"
#include "../engine/object.h"
#include "../engine/rd_drmap.h"
#include "ai.h"
#include "car_main.h"
#include "car_whl.h"
#include "settings.h"
#include "snd_main.h"
#include "vehicles.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\Car_cops.cpp"
#define NOT_INITTED "\n%s (%d) Array of active cops not initted yet!"

extern int g_copNameCount;       // 0x004f0bb8
extern std::string g_copNames[]; // 0x00513d38

float GetWidth(int object);  // 0x004196d0
float GetLength(int object); // 0x00419710
void SetShadow(int object);  // 0x00419c80

// Their objects, or -1.
// GLOBAL: SPEL 0x00516d9c
int g_activeCops[ACTIVE_COP_COUNT] = {0};

// Whether any siren is on.
// GLOBAL: SPEL 0x00516dec
int g_sirenOn = 0;

// GLOBAL: SPEL 0x00516df0
int g_activeCopsInitted = 0;

// GLOBAL: SPEL 0x00516df4
int g_sirenCount = 0;

// 0 or 1, changes every 200 ms while a siren is on. Nothing reads it, so the name is likely, not certain.
// GLOBAL: SPEL 0x00516df8
int g_sirenPhase = 0;

// When it last changed.
// GLOBAL: SPEL 0x00516dfc
unsigned int g_sirenTickTime = 0;

// SYNTHETIC: SPEL 0x00414ff0
// $CRT_CPP_Initializer

// It lies between ai_wmap.cpp and Car_cops.cpp, so the file is a guess.
// FUNCTION: SPEL 0x00414cb0
void InitActiveCops()
{
    for (int i = 0; i < ACTIVE_COP_COUNT; i++)
        g_activeCops[i] = -1;
    g_activeCopsInitted = 1;
}

// FUNCTION: SPEL 0x00414cd0
int FindFreeActiveCop()
{
    if (!g_activeCopsInitted)
        FatalError(NOT_INITTED, SOURCE, 84);
    for (int i = 0; i < ACTIVE_COP_COUNT; i++)
        if (g_activeCops[i] == -1)
            return i;
    return -1;
}

// FUNCTION: SPEL 0x00414d10
int FindActiveCop(int object)
{
    if (!g_activeCopsInitted)
        FatalError(NOT_INITTED, SOURCE, 116);
    for (int i = 0; i < ACTIVE_COP_COUNT; i++)
        if (g_activeCops[i] == object)
            return i;
    return -1;
}

// A police car that switches its siren off stays in the list: the original only looks it up.
// FUNCTION: SPEL 0x00414d50
void SetActiveCop(int object, int on)
{
    if (!g_activeCopsInitted)
        FatalError(NOT_INITTED, SOURCE, 149);
    if (on)
    {
        if (FindActiveCop(object) == -1)
        {
            int index = FindFreeActiveCop();
            if (index != -1)
                g_activeCops[index] = object;
        }
    }
    else
    {
        FindActiveCop(object);
    }
}

// FUNCTION: SPEL 0x00414db0
void SetSiren(int object, int on)
{
    if (on)
    {
        g_sirenCount++;
    }
    else
    {
        g_sirenCount--;
        if (g_sirenCount < 0)
            g_sirenCount = 0;
    }
    SetActiveCop(object, on);
    g_sirenOn = g_sirenCount != 0;
}

// Switches a flag every 200 milliseconds while a siren is on.
// FUNCTION: SPEL 0x00414e00
void UpdateSiren()
{
    if (g_sirenOn)
    {
        unsigned int now = GetTickCount();
        if (GetTickCount() - g_sirenTickTime >= 200)
        {
            g_sirenTickTime = now;
            g_sirenPhase = g_sirenPhase == 0;
        }
    }
}

// FUNCTION: SPEL 0x00414e50
void InitAllCops()
{
    InitCops();
    InitActiveCops();
}

// Turns an object into a police car of the first kind.
// FUNCTION: SPEL 0x00414e60
void MakeCop(int object)
{
    Vector3 velocity(0.0f, 0.0f, 0.0f);
    g_objects[object].m_previousChunk = g_objects[object].m_chunk;
    if (g_direction == 0)
    {
        if (g_isBritish == 1)
            g_objects[object].m_isOpposite = 0;
        else
            g_objects[object].m_isOpposite = 1;
    }
    else
    {
        if (g_isBritish == 1)
            g_objects[object].m_isOpposite = 1;
        else
            g_objects[object].m_isOpposite = 0;
    }
    Object& cop = g_objects[object];
    cop.m_waypoint = FindNearestWaypoint(object, cop.m_isOpposite);
    g_objects[object].m_frameHandler = UpdateCop;
    if (g_copNameCount == -1)
        FatalError("%s (%d) Cop names not initted yet!", SOURCE, 356);
    if (g_copNameCount < 2)
        FatalError("%s (%d) Minimal %d cops need to be defined (first is default, second is roadblock cop)!", SOURCE,
                   362, 2);
    int mass = g_vehicles.Get(g_copNames[0]).m_mass;
    float length = GetLength(object);
    float width = GetWidth(object);
    SetObjectBody(object, velocity, 0.0f, (float)mass, 0.3f, length, width);
    AddToWaypoint(object, 0);
    SetShadow(object);
    AddCopLights(object);
    AddToCarList(object, CAR_COP);
    AddMovingObject(object);
    g_objects[object].m_isAlwaysHandled = 1;
    SetObjectSound(object, "POLITIE_SIRENE");
}
