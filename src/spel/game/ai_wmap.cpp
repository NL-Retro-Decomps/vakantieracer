// Which waypoints are free. Original file: RED\Game\prog\ai_wmap.cpp. The names are ours.
#include <iostream>

// GLOBAL: SPEL 0x00516cd1
// _Ios_init

// GLOBAL: SPEL 0x00516cd0
// _Wios_init

#include <float.h>
#include <stdlib.h>

#include "../dxdraw/font.h"
#include "../dxdraw/initlib.h"
#include "../engine/ifc_main.h"
#include "../engine/object.h"
#include "../engine/rd_drmap.h"
#include "../engine/waypoint.h"
#include "../inputlib/cinputmanager.h"
#include "ai.h"
#include "controls.h"
#include "plr_car.h"
#include "settings.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\ai_wmap.cpp"

const int WAY_COUNT = 8;

struct Way
{
    int m_object; // -1 when the way is free
    int m_chunk;
    int m_waypoint;
    int m_unk0x0c;
    int m_driveDirection; // 1 forward, -1 backward, after the messages of GetWayLink; nothing sets -1
    int m_direction; // 1 along the chunks, -1 against them
};

// GLOBAL: SPEL 0x00516cd8
Way g_wayRecords[WAY_COUNT];

// SYNTHETIC: SPEL 0x00414b20
// $CRT_CPP_Initializer

// This and the next one lie between ai_radio.cpp and ai_wmap.cpp.
// FUNCTION: SPEL 0x004135d0
int FindWay(int value)
{
    int i;
    for (i = 0; i < WAY_COUNT; i++)
        if (g_wayRecords[i].m_object == value)
            break;
    if (i == WAY_COUNT)
        return -1;
    return i;
}

// FUNCTION: SPEL 0x00413600
int FindFreeWay()
{
    int i;
    for (i = 0; i < WAY_COUNT; i++)
        if (g_wayRecords[i].m_object < 0)
            break;
    if (i == WAY_COUNT)
        return -1;
    return i;
}

// The waypoint of the chunk that is closest to the given one: on the left (0), on the right (1) or on
// both sides (-1). The range only makes it look at the same waypoints more often.
// FUNCTION: SPEL 0x00413630
int FindClosestWaypoint(int waypoint, int side, int chunk, int range)
{
    int closest = -1;
    Vector3 other;
    float distance;
    float closestDistance = 3.4e38f;
    if (side != 1 && side != 0 && side != -1)
        FatalError("%s(%d): Illegal side %d.\n", SOURCE, 141, side);
    Vector3 position = g_waypoints[waypoint].m_position;
    Log("Chunk = %d, Position = (%f,%f,%f).\n", chunk, position.x, position.y, position.z);
    if (side == 1 || side == -1)
    {
        Log("%d waypoints on the RIGHT.\n", g_chunks[chunk].m_oppositeLaneCount);
        for (int i = -range; i < range; i++)
        {
            WrapChunk(chunk + i);
            for (int j = 0; j < g_chunks[chunk].m_oppositeLaneCount; j++)
            {
                Log("Checking index %d.\n", j);
                int index = g_chunks[chunk].m_oppositeLanes[j];
                Log("Waypoint %d found.\n", index);
                other = g_waypoints[index].m_position;
                Log("WP Position = (%f,%f,%f).\n", other.x, other.y, other.z);
                Vector3 difference = other - position;
                Log("Difference = (%f,%f,%f).\n", difference.x, difference.y, difference.z);
                distance = Magnitude(difference);
                Log("Distance = %f.\n", distance);
                Log("Closest = %f.\n", closestDistance);
                if (distance < closestDistance)
                {
                    closest = index;
                    closestDistance = distance;
                    Log("Setting closest wp index to %d, and distance to %f.\n", index, distance);
                }
            }
        }
    }
    if (side == 0 || side == -1)
    {
        Log("%d waypoints on the LEFT.\n", g_chunks[chunk].m_laneCount);
        for (int i = -range; i < range; i++)
        {
            WrapChunk(chunk + i);
            for (int j = 0; j < g_chunks[chunk].m_laneCount; j++)
            {
                Log("Checking index %d.\n", j);
                int index = g_chunks[chunk].m_lanes[j];
                Log("Waypoint %d found.\n", index);
                other = g_waypoints[index].m_position;
                Log("WP Position = (%f,%f,%f).\n", other.x, other.y, other.z);
                Vector3 difference = other - position;
                Log("Difference = (%f,%f,%f).\n", difference.x, difference.y, difference.z);
                distance = Magnitude(difference);
                Log("Distance = %f.\n", distance);
                Log("Closest = %f.\n", closestDistance);
                if (distance < closestDistance)
                {
                    closest = index;
                    closestDistance = distance;
                    Log("Setting closest wp index to %d, and distance to %f.\n", index, distance);
                }
            }
        }
    }
    Log("Return WP index %d.\n", closest);
    return closest;
}

// FUNCTION: SPEL 0x00413af0
int ClearWays()
{
    for (int i = 0; i < WAY_COUNT; i++)
    {
        g_wayRecords[i].m_object = -1;
        g_wayRecords[i].m_chunk = -1;
        g_wayRecords[i].m_waypoint = -1;
        g_wayRecords[i].m_driveDirection = 0;
        g_wayRecords[i].m_direction = 0;
    }
    return 1;
}

// Gives the car a way of its own. -2 when it has one already, -1 when all are taken. The callers give
// four more arguments, which are not used.
// FUNCTION: SPEL 0x00413b20
int AddWay(int object, int, int, int, int)
{
    if (FindWay(object) >= 0)
        return -2;
    int index = FindFreeWay();
    if (index >= 0)
    {
        g_wayRecords[index].m_object = object;
        g_wayRecords[index].m_chunk = g_objects[object].m_chunk;
        g_wayRecords[index].m_driveDirection = 1;
        if (g_isBritish != 1)
        {
            g_wayRecords[index].m_direction = 1;
            g_wayRecords[index].m_waypoint = FindNearestWaypoint(g_wayRecords[index].m_object, 1);
        }
        else
        {
            g_wayRecords[index].m_direction = -1;
            g_wayRecords[index].m_waypoint = FindNearestWaypoint(g_wayRecords[index].m_object, 0);
        }
    }
    return index;
}

// FUNCTION: SPEL 0x00413bd0
int RemoveWay(int index)
{
    if (index < WAY_COUNT && index >= 0)
    {
        g_wayRecords[index].m_object = -1;
        g_wayRecords[index].m_waypoint = -1;
        g_wayRecords[index].m_driveDirection = 0;
        g_wayRecords[index].m_chunk = -1;
        g_wayRecords[index].m_unk0x0c = -1;
        g_wayRecords[index].m_direction = 0;
        return 1;
    }
    return 0;
}

// The check never fails: no number is both too high and too low.
// FUNCTION: SPEL 0x00413c20
int GetWayWaypoint(int index)
{
    if (index >= WAY_COUNT && index < 0)
        return -1;
    return g_wayRecords[index].m_waypoint;
}

// Follows a link of a waypoint like GetWaypointLink, for a way that can go against its side of the road.
// Where it looks for the waypoint that leads to this one, it gives this one back.
// FUNCTION: SPEL 0x00413c40
int GetWayLink(int index, int waypoint, int link)
{
    int chunk;
    int i;
    if (g_wayRecords[index].m_direction == 1 && g_wayRecords[index].m_driveDirection == 1)
    {
        switch (link)
        {
        case 0:
            return g_waypoints[waypoint].m_right;
        case 1:
            return g_waypoints[waypoint].m_ahead;
        case 2:
            return g_waypoints[waypoint].m_left;
        case 3:
            return g_waypoints[waypoint].m_behind;
        }
        return -1;
    }
    if (g_wayRecords[index].m_direction == -1 && g_wayRecords[index].m_driveDirection == -1)
    {
        chunk = WrapChunk(g_wayRecords[index].m_chunk + 1);
        switch (link)
        {
        case 0:
            for (i = 0; i < g_chunks[chunk].m_laneCount; i++)
            {
                int next = g_waypoints[g_chunks[chunk].m_lanes[i]].m_right;
                if (next == waypoint)
                    return next;
            }
            return -1;
        case 1:
            return g_waypoints[waypoint].m_behind;
        case 2:
            if (g_waypoints[waypoint].m_flags & 8)
            {
                PrintText(0, 10, 50, "%d: SIDESWITCH FROM LEFT SIDE BACKWARD TO RIGHT SIDE FORWARD", 0);
                int closest = FindClosestWaypoint(waypoint, 1, g_wayRecords[index].m_chunk, 10);
                return g_waypoints[closest].m_ahead;
            }
            for (i = 0; i < g_chunks[chunk].m_laneCount; i++)
            {
                int next = g_waypoints[g_chunks[chunk].m_lanes[i]].m_left;
                if (next == waypoint)
                    return next;
            }
            return -1;
        case 3:
            return g_waypoints[waypoint].m_ahead;
        }
        return -1;
    }
    if (g_wayRecords[index].m_direction == 1 && g_wayRecords[index].m_driveDirection == -1)
    {
        chunk = WrapChunk(g_wayRecords[index].m_chunk - 1);
        switch (link)
        {
        case 0:
            for (i = 0; i < g_chunks[chunk].m_oppositeLaneCount; i++)
            {
                int next = g_waypoints[g_chunks[chunk].m_oppositeLanes[i]].m_right;
                if (next == waypoint)
                    return next;
            }
            return -1;
        case 1:
            return g_waypoints[waypoint].m_behind;
        case 2:
            if (g_waypoints[waypoint].m_flags & 8)
            {
                PrintText(0, 10, 50, "%d: SIDESWITCH FROM RIGHT SIDE BACKWARD TO LEFT SIDE FORWARD", 0);
                int closest = FindClosestWaypoint(waypoint, 0, g_wayRecords[index].m_chunk, 10);
                return g_waypoints[closest].m_ahead;
            }
            for (i = 0; i < g_chunks[chunk].m_oppositeLaneCount; i++)
            {
                int next = g_waypoints[g_chunks[chunk].m_oppositeLanes[i]].m_left;
                if (next == waypoint)
                    return next;
            }
            return -1;
        case 3:
            return g_waypoints[waypoint].m_ahead;
        }
        return -1;
    }
    if (g_wayRecords[index].m_direction == -1 && g_wayRecords[index].m_driveDirection == 1)
    {
        switch (link)
        {
        case 0:
            if (g_waypoints[waypoint].m_flags & 8)
            {
                PrintText(0, 10, 50, "%d: SIDESWITCH FROM RIGHT SIDE FORWARD TO LEFT SIDE BACKWARD", 0);
                int closest = FindClosestWaypoint(waypoint, 1, g_wayRecords[index].m_chunk, 10);
                return g_waypoints[closest].m_behind;
            }
            return g_waypoints[waypoint].m_right;
        case 1:
            return g_waypoints[waypoint].m_ahead;
        case 2:
            return g_waypoints[waypoint].m_left;
        case 3:
            return g_waypoints[waypoint].m_behind;
        }
        return -1;
    }
    return -1;
}

// FUNCTION: SPEL 0x00414000
int GetWaypointPosition(int waypoint, Vector3* position)
{
    *position = g_waypoints[waypoint].m_position;
    return 1;
}

// Copies the objects on the waypoint and puts -1 after the last one.
// FUNCTION: SPEL 0x00414030
int GetWaypointObjects(int waypoint, int* objects)
{
    int i;
    for (i = 0; i < g_waypoints[waypoint].m_objectCount; i++)
        objects[i] = g_waypoints[waypoint].GetObject(i);
    objects[i] = -1;
    return g_waypoints[waypoint].m_objectCount;
}

// FUNCTION: SPEL 0x004140a0
int GetLaneCounts(int chunk, int* lanes, int* oppositeLanes)
{
    *oppositeLanes = g_chunks[chunk].m_oppositeLaneCount;
    *lanes = g_chunks[chunk].m_laneCount;
    return 1;
}

// The lane of a waypoint in its chunk, or -1.
// FUNCTION: SPEL 0x004140e0
int GetLane(int chunk, int waypoint)
{
    int i;
    for (i = 0; i < g_chunks[chunk].m_laneCount; i++)
        if (waypoint == g_chunks[chunk].m_lanes[i])
            return i;
    for (i = 0; i < g_chunks[chunk].m_oppositeLaneCount; i++)
        if (waypoint == g_chunks[chunk].m_oppositeLanes[i])
            return i;
    return -1;
}

// The speed of the slowest moving car on the waypoint that the object faces, or 500.
// FUNCTION: SPEL 0x00414140
float GetSlowestSpeed(int object, int waypoint)
{
    float slowest = 500.0f;
    if (g_waypoints[waypoint].m_objectCount > 0)
    {
        for (int i = 0; i < g_waypoints[waypoint].m_objectCount; i++)
        {
            int other = g_waypoints[waypoint].GetObject(i);
            if (other != object && g_objects[other].m_isOn == 1 && g_objects[other].m_speed < slowest)
            {
                int bearing = GetBearing(object, g_objectTypes[g_objects[other].m_type].m_position);
                if (bearing < 1024 || bearing > 3072)
                    slowest = g_objects[other].m_speed;
            }
        }
    }
    return slowest;
}

// Whether no slower car is in the way. Traffic in state 1 does not count.
// FUNCTION: SPEL 0x00414220
bool CanGoStraight(int object, int waypoint, bool unused)
{
    bool blocked = false;
    if (g_waypoints[waypoint].m_flags & 4)
        return false;
    if (g_waypoints[waypoint].m_objectCount > 0)
    {
        for (int i = 0; i < g_waypoints[waypoint].m_objectCount; i++)
        {
            if (blocked)
                return false;
            int other = g_waypoints[waypoint].GetObject(i);
            int record = FindTraffic(other);
            bool ignored = false;
            if (record != -1 && g_trafficCars[record].m_state == 1)
                ignored = true;
            if (g_objects[other].m_isOn == 1)
            {
                int bearing = GetBearing(object, g_objectTypes[g_objects[other].m_type].m_position);
                if (bearing > 512 && bearing < 3072 && g_objects[other].m_speed < g_objects[object].m_speed && !ignored)
                    blocked = true;
            }
        }
        if (blocked)
            return false;
    }
    return true;
}

// Whether no moving car is on the waypoint.
// FUNCTION: SPEL 0x00414360
bool IsWaypointEmpty(int waypoint)
{
    for (int i = 0; i < g_waypoints[waypoint].m_objectCount; i++)
        if (g_objects[g_waypoints[waypoint].GetObject(i)].m_isOn == 1)
            return false;
    return true;
}

// It looks at the same waypoint behind it each time. The first and the last argument are not used.
// FUNCTION: SPEL 0x004143b0
bool CanGoSideways(int object, int waypoint, int lanes, bool unused)
{
    if (g_waypoints[waypoint].m_flags & 4)
        return false;
    for (int i = 0; i < lanes; i++)
    {
        if (g_waypoints[waypoint].m_behind == -1)
            break;
        if (!IsWaypointEmpty(g_waypoints[waypoint].m_behind))
            return false;
    }
    return true;
}

// The waypoint to the right (0), ahead (1) or to the left (2) when the car can go there, or -1.
// FUNCTION: SPEL 0x00414400
int FindWaypointBeside(int object, int waypoint, int side, int lanes, bool unused)
{
    int next;
    switch (side)
    {
    case 2:
        next = g_waypoints[waypoint].m_left;
        if (next != -1 && CanGoSideways(object, next, lanes, unused) == true)
            return next;
        break;
    case 1:
        next = g_waypoints[waypoint].m_ahead;
        if (next != -1 && CanGoStraight(object, next, unused) == true)
            return next;
        break;
    case 0:
        next = g_waypoints[waypoint].m_right;
        if (next != -1 && CanGoSideways(object, next, lanes, unused) == true)
            return next;
        break;
    }
    return -1;
}

// Whether the player is on the same waypoint or on one of those behind it, and uses the horn.
// FUNCTION: SPEL 0x004144d0
bool IsPlayerBehind(int object, int distance)
{
    int waypoint = g_objects[object].m_waypoint;
    for (int i = 0; i < distance; i++)
    {
        if (waypoint == -1)
            break;
        for (int j = 0; j < g_waypoints[waypoint].m_objectCount; j++)
            if (g_waypoints[waypoint].GetObject(j) == g_playerObject && GetControls()->IsHornPressed())
                return true;
        waypoint = g_waypoints[waypoint].m_behind;
    }
    return false;
}

// Whether the player is one to three waypoints ahead and drives the other way.
// FUNCTION: SPEL 0x00414560
bool IsPlayerComing(int object)
{
    int i = 0;
    int waypoint = g_objects[object].m_waypoint;
    int second, third;
    while (i < 1)
    {
        waypoint = g_waypoints[waypoint].m_ahead;
        if (waypoint == -1)
            return false;
        second = g_waypoints[waypoint].m_ahead;
        if (second != -1)
            third = g_waypoints[second].m_ahead;
        if (waypoint == g_objects[g_playerObject].m_waypoint || second == g_objects[g_playerObject].m_waypoint ||
            third == g_objects[g_playerObject].m_waypoint)
        {
            int playerAngle = (int)g_objectTypes[g_objects[g_playerObject].m_type].m_angle;
            int angle = (int)g_objectTypes[g_objects[object].m_type].m_angle;
            int difference = angle - playerAngle;
            if (difference > 0)
                difference &= 0xfff;
            difference = abs(difference);
            if (difference > 1792 && difference < 2304)
                return true;
            return false;
        }
        i++;
    }
    return false;
}

// Whether the player is on the same waypoint and in front of the object.
// FUNCTION: SPEL 0x00414660
bool IsPlayerInFront(int object)
{
    if (g_objects[object].m_waypoint != g_objects[g_playerObject].m_waypoint)
        return false;
    int bearing = GetBearing(object, g_objectTypes[g_objects[g_playerObject].m_type].m_position);
    if (bearing >= 1024 && bearing <= 3072)
        return false;
    return true;
}

// Follows a link: 0 right, 1 ahead, 2 left, 3 back. 4 and 5 lead to the right and the left of the
// one two steps back, 6 and 7 to the ones behind the right and the left.
// FUNCTION: SPEL 0x004146e0
int GetWaypointLink(int waypoint, int link)
{
    if (waypoint < 0)
        FatalError("(%s):%d Illegal current waypoint given (%d)", SOURCE, 1245, waypoint);
    int next;
    switch (link)
    {
    case 1:
        return g_waypoints[waypoint].m_ahead;
    case 2:
        return g_waypoints[waypoint].m_left;
    case 0:
        return g_waypoints[waypoint].m_right;
    case 6:
        next = g_waypoints[waypoint].m_right;
        if (next >= 0)
        {
            next = g_waypoints[next].m_behind;
            if (next >= 0)
                return next;
        }
        next = g_waypoints[waypoint].m_behind;
        if (next < 0)
            return -1;
        next = g_waypoints[next].m_right;
        if (next >= 0)
            return next;
        return -1;
    case 7:
        next = g_waypoints[waypoint].m_left;
        if (next >= 0)
        {
            next = g_waypoints[next].m_behind;
            if (next >= 0)
                return next;
        }
        next = g_waypoints[waypoint].m_behind;
        if (next < 0)
            return -1;
        next = g_waypoints[next].m_left;
        if (next >= 0)
            return next;
        return -1;
    case 3:
        return g_waypoints[waypoint].m_behind;
    case 4:
    case 5:
        next = g_waypoints[waypoint].m_behind;
        if (next < 0)
            return -1;
        next = g_waypoints[next].m_behind;
        if (next < 0)
            return -1;
        if (link == 4)
            return g_waypoints[next].m_right;
        return g_waypoints[next].m_left;
    default:
        return -1;
    }
}

// The object on the waypoint that is nearest to the given one, or -1.
// FUNCTION: SPEL 0x00414830
int FindNearestObject(int object, int waypoint)
{
    float shortest = FLT_MAX;
    int nearest = -1;
    if (waypoint < 0)
        ShowError(0, "(%s):%d Illegal waypoint %d passed", SOURCE, 1382, waypoint);
    int count = g_waypoints[waypoint].m_objectCount;
    for (int i = 0; i < count; i++)
    {
        int other = g_waypoints[waypoint].GetObject(i);
        if (object != other)
        {
            ObjectType* a = &g_objectTypes[g_objects[object].m_type];
            ObjectType* b = &g_objectTypes[g_objects[other].m_type];
            float x = a->m_position.x - b->m_position.x;
            float z = a->m_position.z - b->m_position.z;
            float distance = z * z + x * x;
            if (distance < shortest)
            {
                shortest = distance;
                nearest = other;
            }
        }
    }
    return nearest;
}

// FUNCTION: SPEL 0x00414940
bool IsPlayerOnWaypoint(int waypoint)
{
    int count = g_waypoints[waypoint].m_objectCount;
    for (int i = 0; i < count; i++)
        if (g_playerObject == g_waypoints[waypoint].GetObject(i))
            return true;
    return false;
}

// The speed of the slowest traffic car on the waypoint. From here on the functions lie between
// ai_wmap.cpp and Car_cops.cpp, so the file is a guess.
// FUNCTION: SPEL 0x00414990
float GetSlowestTraffic(int waypoint)
{
    float slowest = FLT_MAX;
    int count = g_waypoints[waypoint].m_objectCount;
    for (int i = 0; i < count; i++)
    {
        int object = g_waypoints[waypoint].GetObject(i);
        if (FindTraffic(object) != -1 && g_objects[object].m_speed < slowest)
            slowest = g_objects[object].m_speed;
    }
    return slowest;
}

// The side on which the lane of the target lies: 1, 2, or 0 for the same lane. This one lies
// between ai_wmap.cpp and Car_cops.cpp.
// FUNCTION: SPEL 0x00414a20
int GetLaneTowardTarget(int record)
{
    int object = g_aiRecords[record].m_object;
    int target = g_aiRecords[record].m_target;
    int waypoint = g_objects[object].m_waypoint;
    int lane = GetLane(g_objects[object].m_chunk, waypoint);
    int targetWaypoint = g_objects[target].m_waypoint;
    int targetLane = GetLane(g_objects[target].m_chunk, targetWaypoint);
    if (lane < targetLane)
        return 1;
    if (lane > targetLane)
        return 2;
    return 0;
}

// Whether anything is on the side of the chunk that the player drives on.
// FUNCTION: SPEL 0x00414aa0
bool IsChunkOccupied(int chunk)
{
    int count;
    int side = 1;
    if (g_isBritish == 1)
    {
        count = g_chunks[chunk].m_laneCount;
        side = 0;
    }
    else
        count = g_chunks[chunk].m_oppositeLaneCount;
    for (int i = 0; i < count; i++)
    {
        if (g_waypoints[GetLaneWaypoint(chunk, i, side)].m_objectCount != 0)
            return true;
    }
    return false;
}

// FUNCTION: SPEL 0x00414b50
bool Controls::IsHornPressed()
{
    return GetInputManager()->GetValue(std::string(g_hornAction), 0) > 0.0f;
}
