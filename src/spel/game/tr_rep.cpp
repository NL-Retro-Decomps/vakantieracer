// The repair of the player's car, trigger 2. The file has no known name, so this one is ours, like the other
// names.
#include "../engine/object.h"
#include "../engine/waypoint.h"
#include "events.h"
#include "plr_car.h"
#include "plr_main.h"
#include "triggers.h"

// Trigger 2.
// FUNCTION: SPEL 0x00441540
void TriggerRepair(int object)
{
    if (g_waypoints[g_objects[object].m_waypoint].m_type == 2)
    {
        if (g_turboLevel)
            SetTurboAmount(100);
        SetPlayerDamage(0);
        PlaySample("REPAIR", 0);
        g_message = 48;
    }
}

// SYNTHETIC: SPEL 0x004415a0
// $CRT_CPP_Initializer
