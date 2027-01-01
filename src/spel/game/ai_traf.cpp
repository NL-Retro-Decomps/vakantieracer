// Moves the cars of the traffic that are out of sight to where the player comes. Original file: a
// source between RED\Game\prog\ai_radio.cpp and ai_wmap.cpp. Its name is not known, so ours is a
// guess, like the other names.
#include <iostream>

// GLOBAL: SPEL 0x00516cc5
// _Ios_init

// GLOBAL: SPEL 0x00516cc4
// _Wios_init

#include <stdlib.h>

#include "../engine/ifc_main.h"
#include "../engine/object.h"
#include "../engine/rd_main.h"
#include "../engine/timing.h"
#include "../engine/waypoint.h"
#include "ai.h"
#include "ai_main.h"
#include "ai_traf.h"
#include "car_main.h"
#include "settings.h"

const int TRAFFIC_UNK0x4000 = 0x4000; // StartChase gives it to a police car

void SetChosenLane(int object, int lane);  // 0x004080c0
int AreObjectsNear(int object, int other); // 0x0047cd00

void MoveTraffic(int object, int chunk, int unused);
int IsPlaceFree(int object, int chunk);

inline void MoveListedCar(int index, int chunk)
{
    switch (g_carList[index].m_kind)
    {
    case 3:
        break;
    case 4:
        break;
    default:
        MoveTraffic(g_carList[index].m_object, chunk, 0);
    }
}

// Cars that the player has left behind go to the last chunk that is handled, and the other way round.
// FUNCTION: SPEL 0x00412d50
void RecycleTraffic(int player)
{
    int chunk = g_objects[player].m_chunk;
    int range = g_visibleChunks - 1;
    int half = g_chunkOrderCount / 2;
    int first;
    int last;
    int firstWrapped;
    int lastWrapped;
    int isWrapped = GetChunkRange(chunk, range, &first, &last, &firstWrapped, &lastWrapped);
    for (int i = 0; i < CAR_LIST_COUNT; i++)
    {
        if (g_carList[i].m_isUsed && g_carList[i].m_object != player)
        {
            int place = g_objects[g_carList[i].m_object].m_chunk;
            if (isWrapped)
            {
                if (place < half)
                {
                    if (place > lastWrapped)
                        MoveListedCar(i, first);
                }
                else if (place < first)
                    MoveListedCar(i, lastWrapped);
            }
            else
            {
                if (place < first)
                    MoveListedCar(i, last);
                else if (place > last)
                    MoveListedCar(i, first);
            }
        }
    }
}

// Puts a car on a random lane of a chunk, in one of nine calls.
// FUNCTION: SPEL 0x00412e60
void MoveTraffic(int object, int chunk, int unused)
{
    int lane = 0;
    if (rand() % 100 > 10)
        return;
    int record = FindTraffic(object);
    if (record == -1)
        return;
    if (g_trafficCars[record].m_flags & TRAFFIC_UNK0x4000)
        return;
    int place = WrapChunk(chunk);
    if (g_objects[object].m_ai == -1)
        return;
    int side = g_objects[object].m_isOpposite;
    int direction;
    switch (side)
    {
    case 0:
        if (g_direction == 0)
            direction = g_isBritish == 1;
        else
            direction = g_isBritish != 1;
        break;
    case 1:
        if (g_direction == 0)
            direction = g_isBritish != 1;
        else
            direction = g_isBritish == 1;
        break;
    }
    if (side == 0)
    {
        int count = g_chunks[place].m_laneCount;
        if (count <= 1)
            return;
        lane = rand() % count;
    }
    else if (side == 1)
    {
        int count = g_chunks[place].m_oppositeLaneCount;
        if (count <= 1)
            return;
        lane = rand() % count;
    }
    int waypoint = GetLaneWaypoint(place, lane, side);
    if (!(g_waypoints[waypoint].m_flags & 4))
    {
        if (IsPlaceFree(object, place))
        {
            RemoveFromWaypoint(object);
            Vector3 position = GetLanePosition(place, lane, side);
            AlignWithRoad(object, place, direction);
            g_objectTypes[g_objects[object].m_type].m_position = position;
            g_objects[object].m_unk0x34 = place;
            g_objects[object].m_chunk = place;
            SetChosenLane(object, lane);
            g_objects[object].m_waypoint = waypoint;
            g_aiStates[g_objects[object].m_ai].m_waypoint = waypoint;
            g_aiStates[g_objects[object].m_ai].m_previousWaypoint = waypoint;
            AddToWaypoint(object, 0);
            g_objects[object].m_unk0x58 = 1;
            g_trafficCars[record].m_state = 0;
            g_trafficCars[record].m_timer = 0.0f;
        }
        else
            g_objects[object].m_unk0x58 = 0;
    }
    else
        g_objects[object].m_unk0x58 = 0;
}

// Whether something is on the side of the road where the object drives.
// FUNCTION: SPEL 0x00413130
int IsSideBusy(int chunk, int object)
{
    int count;
    if (!g_objects[object].m_isOpposite)
        count = g_chunks[chunk].m_laneCount;
    else
        count = g_chunks[chunk].m_oppositeLaneCount;
    for (int i = 0; i < count; i++)
        if (g_waypoints[GetLaneWaypoint(chunk, i, g_objects[object].m_isOpposite)].m_objectCount)
            return 1;
    return 0;
}

// The same, but opponents and police cars do not count.
// FUNCTION: SPEL 0x004131d0
int IsSideBusyWithTraffic(int chunk, int object)
{
    int count;
    if (!g_objects[object].m_isOpposite)
        count = g_chunks[chunk].m_laneCount;
    else
        count = g_chunks[chunk].m_oppositeLaneCount;
    for (int i = 0; i < count; i++)
    {
        int waypoint = GetLaneWaypoint(chunk, i, g_objects[object].m_isOpposite);
        int objectCount = g_waypoints[waypoint].m_objectCount;
        if (objectCount)
        {
            for (int j = 0; j < objectCount; j++)
            {
                int other = g_waypoints[waypoint].GetObject(j);
                if (FindAiRecord(other) == -1)
                    return 1;
            }
        }
    }
    return 0;
}

// FUNCTION: SPEL 0x004132c0
int IsPlaceFree(int object, int chunk)
{
    for (int i = -3; i <= 3; i++)
    {
        int place = WrapChunk(chunk + i);
        if (abs(i) <= 1)
        {
            if (IsSideBusy(place, object) == 1)
                return 0;
        }
        else if (IsSideBusyWithTraffic(place, object) == 1)
            return 0;
    }
    return 1;
}

// Whether the object can be put on a waypoint. Nothing that was found calls it. Without always it mostly says no, also
// when the frame rate is below 14.5.
// FUNCTION: SPEL 0x00413320
int IsWaypointFree(int waypoint, int object, int always)
{
    if (!always)
    {
        if (rand() % 30)
            return 0;
        if (1.0f / g_timing.GetElapsed() < 14.5f)
            return 0;
    }
    if (waypoint != -1)
    {
        if (g_waypoints[waypoint].m_objectCount || g_waypoints[g_waypoints[waypoint].m_unk0x14].m_objectCount ||
            g_waypoints[g_waypoints[waypoint].m_behind].m_objectCount)
            return 0;
        int next = g_waypoints[waypoint].m_unk0x14;
        if (next != -1)
        {
            if (g_waypoints[next].m_objectCount)
                return 0;
            next = g_waypoints[next].m_unk0x14;
            if (next != -1 && g_waypoints[next].m_objectCount)
                return 0;
        }
        next = g_waypoints[waypoint].m_behind;
        if (next != -1)
        {
            if (g_waypoints[next].m_objectCount)
                return 0;
            next = g_waypoints[next].m_behind;
            if (next != -1 && g_waypoints[next].m_objectCount)
                return 0;
        }
    }
    for (int i = 0; i < CAR_LIST_COUNT; i++)
        if (g_carList[i].m_isUsed && g_objects[g_carList[i].m_object].m_unk0x58 &&
            AreObjectsNear(object, g_carList[i].m_object) && g_carList[i].m_object != object)
            return 0;
    return 1;
}

// SYNTHETIC: SPEL 0x00413470
// $CRT_CPP_Initializer
