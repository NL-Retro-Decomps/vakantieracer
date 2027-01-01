// Makes the cars of the traffic at the start of a race. Original file: a source between
// RED\Game\prog\car_data.cpp and Car_main.cpp. Its name is not known, so ours is a guess, like the
// other names.
#include <iostream>

// GLOBAL: SPEL 0x00516e09
// _Ios_init

// GLOBAL: SPEL 0x00516e08
// _Wios_init

#include <stdlib.h>

#include "../dxdraw/initlib.h"
#include "../engine/ifc_main.h"
#include "../engine/object.h"
#include "../engine/waypoint.h"
#include "ai_main.h"
#include "ai_traf.h"
#include "car_main.h"
#include "car_whl.h"
#include "plr_car.h"
#include "settings.h"
#include "vehicles.h"

const int TRAFFIC_BEHAVIOR_COUNT = 12;

struct TrafficBehavior
{
    int m_unk0x00;
    int m_behavior;
};

// Only the second number is used.
// GLOBAL: SPEL 0x004f3690
TrafficBehavior g_trafficBehaviors[TRAFFIC_BEHAVIOR_COUNT] = {
    {9, 2}, {9, 3}, {10, 2}, {10, 3}, {13, 2}, {13, 3}, {11, 2}, {12, 2}, {14, 2}, {14, 3}, {15, 2}, {15, 3}};

// GLOBAL: SPEL 0x004f36f0
int g_maxTrafficRight = 8;

// GLOBAL: SPEL 0x004f36f4
int g_maxTrafficLeft = 12;

inline int GetFirstWaypoint(int chunk, int side)
{
    if (side == 0)
    {
        if (g_chunks[chunk].m_laneCount <= 1)
            return 0;
        return GetLaneWaypoint(chunk, 0, 0);
    }
    if (g_chunks[chunk].m_oppositeLaneCount <= 1)
        return 0;
    return GetLaneWaypoint(chunk, 0, side);
}

// These two are functions, because MakeTrafficCar gets other code without them.
inline void StopObject(int object)
{
    g_objects[object].m_isOn = 0;
}

inline void SetObjectBits(int object, int bits)
{
    g_objects[object].m_flags |= bits;
}

// SYNTHETIC: SPEL 0x004167f0
// $CRT_CPP_Initializer

// Makes a car behind the start, further away than the player can see. RecycleTraffic brings it closer. With
// lanes 0 and 1 it drives on the lanes along the chunks, with 2 and 3 on the opposite ones.
// FUNCTION: SPEL 0x00416460
void MakeTrafficCar(int lanes, int number)
{
    std::string name;
    int side;
    int direction;
    if (lanes < 2)
    {
        side = 0;
        direction = g_direction != 0;
    }
    else
    {
        side = 1;
        direction = g_direction == 0;
    }
    int behavior = g_trafficBehaviors[rand() % TRAFFIC_BEHAVIOR_COUNT].m_behavior;
    int chunk = WrapChunk(g_startChunk - number * 3 - g_visibleChunks - 5);
    int type = ChooseTrafficType();
    name = std::string(g_trafficTypes[type].m_name);
    int object = MakeCar(name, chunk, 0, side, direction, HandleTrafficCar, mesh_damage_collision_func, CAR_TRAFFIC);
    int waypoint = GetFirstWaypoint(chunk, side);
    AddAi(object, behavior, waypoint, 0);
    AddTraffic(object, type, 0, side, 0);
    StopObject(object);
    SetObjectBits(object, 3);
    int vehicleType = g_vehicles.Get(name).m_type;
    AddCarLights(vehicleType, object);
}

// FUNCTION: SPEL 0x004166d0
void InitTraffic()
{
    ReadTrafficTypes();
    if (!g_hasTraffic)
    {
        Log("Traffic is disabled!, not initialising traffic\n");
        return;
    }
    int left1 = g_maxTrafficLeft / 2;
    int left2 = g_maxTrafficLeft / 2;
    int right1 = g_maxTrafficRight / 2;
    int right2 = g_maxTrafficRight / 2;
    int count = g_maxTrafficRight + g_maxTrafficLeft;
    if (g_maxTrafficLeft & 1)
        FatalError("Number of vehicles on left side of the road isn't an even number");
    if (g_maxTrafficRight & 1)
        FatalError("Number of vehicles on right side of the road isn't an even number");
    int i = 0;
    while (i < count)
    {
        switch (rand() % 4)
        {
        case 0:
            if (left1 > 0)
            {
                i++;
                MakeTrafficCar(0, left1);
                left1--;
            }
            break;
        case 1:
            if (left2 > 0)
            {
                i++;
                MakeTrafficCar(1, left2);
                left2--;
            }
            break;
        case 2:
            if (right1 > 0)
            {
                i++;
                MakeTrafficCar(2, right1);
                right1--;
            }
            break;
        case 3:
            if (right2 > 0)
            {
                i++;
                MakeTrafficCar(3, right2);
                right2--;
            }
            break;
        }
    }
}
