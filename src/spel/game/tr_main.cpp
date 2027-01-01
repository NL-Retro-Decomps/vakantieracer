// The table of the triggers in the road, and the functions of the short ones. The file has no known name, so
// this one is ours, like the other names, except init_all_triggers. docs/reference/race.md lists the triggers.
#include "../dxdraw/initlib.h"
#include "../engine/ifc_main.h"
#include "../engine/object.h"
#include "ai_radio.h"
#include "events.h"
#include "plr_car.h"
#include "triggers.h"

const int TRIGGER_COUNT = 58;

// In km/h.
// GLOBAL: SPEL 0x004feaa8
int g_speedLimit = -1;

// GLOBAL: SPEL 0x004feab0
void (*g_triggers[256])(int object) = {
    0, TriggerSpeedCamera, TriggerRepair, TriggerNothing, TriggerLimit50, TriggerLimit70, TriggerLimit100,
    TriggerUnk7, TriggerLimit120, TriggerZeroChunk, 0, 0, 0, TriggerStart, TriggerFinish,
    TriggerFinishValid, TriggerFog, TriggerFogEnd, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, TriggerCheckpoint, 0, 0, TriggerPlace48, TriggerPlace49, TriggerPlace50,
    TriggerPlace51, TriggerPlace52, TriggerPlace53, TriggerPlace54, TriggerPlace55, TriggerPlace56,
    TriggerPlace57,
};

// SYNTHETIC: SPEL 0x004413c0
// $CRT_CPP_Initializer

// FUNCTION: SPEL 0x004411f0
void init_all_triggers()
{
    for (int i = 0; i < TRIGGER_COUNT; i++)
        SetTrigger(i, g_triggers[i]);
    StartFogChange();
    TriggerLimit70(g_playerObject);
}

// Nothing calls it.
// FUNCTION: SPEL 0x00441230
void TriggerUndefined(int)
{
    FatalError("Undefined trigger called!");
}

// Trigger 3.
// FUNCTION: SPEL 0x00441240
void TriggerNothing(int)
{
}

// Trigger 1.
// FUNCTION: SPEL 0x00441250
void TriggerSpeedCamera(int object)
{
    if (g_playerSpeed > g_speedLimit && g_objects[object].m_previousChunk < g_objects[object].m_chunk)
    {
        PlaySample("FLITS", 0);
        StartAction(0, InitFlash, UpdateFlash, EndFlash);
    }
}

// The speed limits: triggers 4, 5, 6 and 8.
// FUNCTION: SPEL 0x004412b0
void TriggerLimit50(int)
{
    g_speedLimit = 50;
}

// FUNCTION: SPEL 0x004412c0
void TriggerLimit70(int)
{
    g_speedLimit = 70;
}

// FUNCTION: SPEL 0x004412d0
void TriggerLimit100(int)
{
    g_speedLimit = 100;
}

// FUNCTION: SPEL 0x004412e0
void TriggerLimit120(int)
{
    g_speedLimit = 120;
}

// Trigger 7.
// FUNCTION: SPEL 0x004412f0
void TriggerUnk7(int)
{
    if (g_isAction9Active)
        g_isAction9Done = 1;
    else
        StartAction(9, InitAction9, UpdateAction9, EndAction9);
}

// The places that the police radio names: triggers 48 to 57.
// FUNCTION: SPEL 0x00441320
void TriggerPlace48(int)
{
    g_copRadio.SetPlace(48);
}

// FUNCTION: SPEL 0x00441330
void TriggerPlace49(int)
{
    g_copRadio.SetPlace(49);
}

// FUNCTION: SPEL 0x00441340
void TriggerPlace50(int)
{
    g_copRadio.SetPlace(50);
}

// FUNCTION: SPEL 0x00441350
void TriggerPlace51(int)
{
    g_copRadio.SetPlace(51);
}

// FUNCTION: SPEL 0x00441360
void TriggerPlace52(int)
{
    g_copRadio.SetPlace(52);
}

// FUNCTION: SPEL 0x00441370
void TriggerPlace53(int)
{
    g_copRadio.SetPlace(53);
}

// FUNCTION: SPEL 0x00441380
void TriggerPlace54(int)
{
    g_copRadio.SetPlace(54);
}

// FUNCTION: SPEL 0x00441390
void TriggerPlace55(int)
{
    g_copRadio.SetPlace(55);
}

// FUNCTION: SPEL 0x004413a0
void TriggerPlace56(int)
{
    g_copRadio.SetPlace(56);
}

// FUNCTION: SPEL 0x004413b0
void TriggerPlace57(int)
{
    g_copRadio.SetPlace(57);
}
