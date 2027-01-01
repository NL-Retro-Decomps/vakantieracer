// Objects of type 8, which show two pictures in turn. The file has no known name, so this one is ours, like
// the other names.
#include "../engine/object.h"
#include "gm_clock.h"

// GLOBAL: SPEL 0x0054d344
int g_type8Phase = 0;

void UpdateType8();

// FUNCTION: SPEL 0x004402f0
int HandleType8(int object)
{
    g_objects[object].GetVelocity() *= 0.95f;
    g_objects[object].m_turnSpeed *= 0.95f;
    switch (g_type8Phase)
    {
    case 1:
        g_objectTypes[g_objects[object].m_type].m_index = 0;
        break;
    case 0:
        g_objectTypes[g_objects[object].m_type].m_index = 1;
        break;
    }
    UpdateType8();
    return 1;
}

// FUNCTION: SPEL 0x004403b0
void UpdateType8()
{
    if (IsTimerExpired(7))
    {
        if (!g_type8Phase)
        {
            g_type8Phase = 1;
            SetTimerLimit(7, 1000);
        }
        else
        {
            g_type8Phase = 0;
            SetTimerLimit(7, 500);
        }
    }
}

// FUNCTION: SPEL 0x00440400
void InitType8()
{
    CreateTimer(7, 500, 1);
    ResetTimer(7);
}

// SYNTHETIC: SPEL 0x00440420
// $CRT_CPP_Initializer
