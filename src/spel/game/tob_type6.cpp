// Objects of type 6, which have a clock to blink with, but do not blink. The file has no known name, so this
// one is ours, like the other names.
#include "../engine/object.h"
#include "gm_clock.h"

// GLOBAL: SPEL 0x0054d340
int g_type6Phase = 0;

void UpdateType6();

// Both cases show the same picture, so the object does not blink.
// FUNCTION: SPEL 0x00440200
int HandleType6(int object)
{
    switch (g_type6Phase)
    {
    case 0:
        g_objectTypes[g_objects[object].m_type].m_index = 0;
        break;
    case 1:
        g_objectTypes[g_objects[object].m_type].m_index = 0;
        break;
    }
    UpdateType6();
    return 1;
}

// FUNCTION: SPEL 0x00440250
void UpdateType6()
{
    if (IsTimerExpired(5))
    {
        if (!g_type6Phase)
        {
            g_type6Phase = 1;
            SetTimerLimit(5, 1000);
        }
        else
        {
            g_type6Phase = 0;
            SetTimerLimit(5, 500);
        }
    }
}

// FUNCTION: SPEL 0x004402a0
void InitType6()
{
    CreateTimer(5, 500, 1);
    ResetTimer(5);
}

// SYNTHETIC: SPEL 0x004402c0
// $CRT_CPP_Initializer
