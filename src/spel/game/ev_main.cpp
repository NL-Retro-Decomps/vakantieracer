// The actions of the game, such as the start and the finish. Original file:
// RED\Game\prog\ev_main.cpp. The names are ours. docs/reference/race.md describes the actions.
//
// FatalError gets the path and the line of the original source, so they are written out here.

#include "../dxdraw/initlib.h"
#include "car_snd.h"
#include "events.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\ev_main.cpp"

const int ACTION_COUNT = 13;

struct Action
{
    void (*m_init)();
    int (*m_update)(); // not 0 when the action is done
    void (*m_end)();
    int m_inactive;
};

// GLOBAL: SPEL 0x0051a1d8
Action g_actions[ACTION_COUNT] = {0};

// GLOBAL: SPEL 0x0051a2a8
int g_actionsInitted = 0;

// GLOBAL: SPEL 0x004f8538
int g_message = -1;

// 1 when the player drives a police car.
// GLOBAL: SPEL 0x0054cfd0
int g_isCop = 0;

// 1 while the starting lights run, 0 before and after that, -1 when the stage has none.
// GLOBAL: SPEL 0x004fe388
int g_startLights = -1;

// GLOBAL: SPEL 0x0054cf48
EngineSound g_engineSound;

int CheckActionIndex(const char* source, int line, int index);
void DeleteAction(int index);

// FUNCTION: SPEL 0x00429a70
void ClearAction(int index)
{
    g_actions[CheckActionIndex(SOURCE, 39, index)].m_inactive = 1;
    g_actions[CheckActionIndex(SOURCE, 40, index)].m_update = 0;
    g_actions[CheckActionIndex(SOURCE, 41, index)].m_init = 0;
    g_actions[CheckActionIndex(SOURCE, 42, index)].m_end = 0;
}

// FUNCTION: SPEL 0x00429af0
int UpdateAction(int index)
{
    if (!g_actions[CheckActionIndex(SOURCE, 58, index)].m_update)
        FatalError("%s (%d) NULL pointer for command function. Index=%d", SOURCE, 60, index);
    return g_actions[CheckActionIndex(SOURCE, 63, index)].m_update();
}

// FUNCTION: SPEL 0x00429b50
void InitAction(int index)
{
    if (g_actions[CheckActionIndex(SOURCE, 79, index)].m_init)
        g_actions[CheckActionIndex(SOURCE, 81, index)].m_init();
}

// FUNCTION: SPEL 0x00429b90
void EndAction(int index)
{
    if (g_actions[CheckActionIndex(SOURCE, 98, index)].m_end)
        g_actions[CheckActionIndex(SOURCE, 100, index)].m_end();
}

// FUNCTION: SPEL 0x00429bd0
int CheckActionIndex(const char* source, int line, int index)
{
    if (index < 0 || index >= ACTION_COUNT)
        FatalError("%s (%d) Illegal game action index:%d!", source, line, index);
    return index;
}

// FUNCTION: SPEL 0x00429c00
void InitActions()
{
    for (int i = 0; i < ACTION_COUNT; i++)
        ClearAction(i);
    g_actionsInitted = 1;
}

// FUNCTION: SPEL 0x00429c20
void DeleteActions()
{
    if (!g_actionsInitted)
        FatalError("%s (%d) Game actions not initted!", SOURCE, 165);
    for (int i = 0; i < ACTION_COUNT; i++)
        if (!g_actions[CheckActionIndex(SOURCE, 172, i)].m_inactive)
            DeleteAction(i);
    g_actionsInitted = 0;
}

// FUNCTION: SPEL 0x00429c80
void StartAction(int index, void (*init)(), int (*update)(), void (*end)())
{
    if (!g_actionsInitted)
        FatalError("%s (%d) Game Actions not initted!", SOURCE, 199);
    if (g_actions[CheckActionIndex(SOURCE, 203, index)].m_inactive)
    {
        g_actions[CheckActionIndex(SOURCE, 209, index)].m_update = update;
        g_actions[CheckActionIndex(SOURCE, 210, index)].m_init = init;
        g_actions[CheckActionIndex(SOURCE, 211, index)].m_end = end;
        InitAction(index);
        g_actions[CheckActionIndex(SOURCE, 217, index)].m_inactive = 0;
    }
}

// FUNCTION: SPEL 0x00429d50
void DeleteAction(int index)
{
    if (!g_actionsInitted)
        FatalError("%s (%d) Game Actions not initted!", SOURCE, 235);
    if (g_actions[CheckActionIndex(SOURCE, 239, index)].m_inactive)
        FatalError("%s (%d) Trying to delete a free game action slot! Index=%d", SOURCE, 241, index);
    EndAction(index);
    ClearAction(index);
}

// FUNCTION: SPEL 0x00429dc0
void UpdateActions()
{
    if (!g_actionsInitted)
        FatalError("%s (%d) Game actions not initted!", SOURCE, 268);
    for (int i = 0; i < ACTION_COUNT; i++)
        if (!g_actions[CheckActionIndex(SOURCE, 275, i)].m_inactive)
            if (UpdateAction(i))
                DeleteAction(i);
}

// The action START_ENGINES waits for the starting lights.
// FUNCTION: SPEL 0x00429e30
void InitStartEngines()
{
    PlaySample("START_ENGINES", 0);
    if (g_startLights != -1)
        g_startLights = 1;
    g_engineSound.Start();
}

// FUNCTION: SPEL 0x00429e60
int UpdateStartEngines()
{
    if (g_startLights != 0 && g_startLights != -1)
        return 0;
    PlaySample("GO", 0);
    return 1;
}

// FUNCTION: SPEL 0x00429e90
void EndStartEngines()
{
    SetGameState(0);
    if (g_isCop)
        g_message = 47;
}

// SYNTHETIC: SPEL 0x00429eb0
// $CRT_CPP_Initializer
