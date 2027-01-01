// The path that an opponent takes. Original file: RED\Game\prog\ai_path.cpp. Its functions
// lie between the start-up function of ai_nwtrf.cpp (0x0040dcb0) and its own (0x0040f8c0).
// The names are ours. docs/reference/ai.md describes how a path is chosen.
//
// FatalError gets the path and the line of the original source, so they are written out here.
#include <iostream>

// GLOBAL: SPEL 0x00516726
// _Ios_init

// GLOBAL: SPEL 0x00516725
// _Wios_init

#include <float.h>
#include <math.h>

#include "../dxdraw/initlib.h"
#include "../engine/ifc_main.h"
#include "../engine/object.h"
#include "../engine/rd_drmap.h"
#include "../engine/rd_main.h"
#include "../engine/timing.h"
#include "../engine/waypoint.h"
#include "ai.h"
#include "ai_main.h"
#include "ai_path.h"
#include "paths.h"
#include "plr_car.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\ai_path.cpp"

// The waypoints and the objects on them. Defined in ai_wmap.cpp.
int AddWay(int object, int, int, int, int);                   // 0x00413b20
int RemoveWay(int index);                                     // 0x00413bd0
int GetWayWaypoint(int index);                                // 0x00413c20
int GetWayLink(int index, int waypoint, int link);            // 0x00413c40
int GetWaypointPosition(int waypoint, Vector3* position);     // 0x00414000
int GetWaypointObjects(int waypoint, int* objects);           // 0x00414030
int GetLaneCounts(int chunk, int* lanes, int* oppositeLanes); // 0x004140a0
int GetLane(int chunk, int waypoint);                         // 0x004140e0
float GetSlowestSpeed(int object, int waypoint);              // 0x00414140
int GetWaypointLink(int waypoint, int link);                  // 0x004146e0
float GetSlowestTraffic(int waypoint);                        // 0x00414990

void HoldSpeed(int record, Vector3 position); // 0x00401520
void DriveRacer(int record);                  // 0x00410250
void RollCar(int object);                     // 0x00416a00
void PitchCar(int object);                    // 0x00416b10
void PutOnGround(int object);                 // 0x00416d50
void SteerWhileSliding(int record);           // 0x00418150

inline ObjectType& GetObjectType(int object)
{
    return g_objectTypes[g_objects[object].m_type];
}

// What ScanPath tried at one waypoint.
#pragma pack(push, 1)
struct ScanStep
{
    bool m_isTried[3];
    int m_waypoint;
};

// A step with a constructor. ScanPath does not call it, so a type of its own is a guess.
struct ClearScanStep : ScanStep
{
    ClearScanStep();
};
#pragma pack(pop)

// How far the point of the path was at the last call of FollowPath.
// GLOBAL: SPEL 0x004f2440
float g_pathDistance = FLT_MAX;

// GLOBAL: SPEL 0x005166d0
int g_objectsAhead[10];

// GLOBAL: SPEL 0x005166f8
PathOption g_pathOptions[PATH_OPTION_COUNT];

// FUNCTION: SPEL 0x0040deb0
ClearScanStep::ClearScanStep()
{
    m_isTried[0] = false;
    m_isTried[1] = false;
    m_isTried[2] = false;
    m_waypoint = -1;
}

// FUNCTION: SPEL 0x0040ded0
PathOption::PathOption()
{
    m_isUsable = true;
    m_speed = FLT_MAX;
    m_waypoint = -1;
}

// FUNCTION: SPEL 0x0040def0
void PathOption::Reset()
{
    m_isUsable = true;
    m_speed = FLT_MAX;
    m_waypoint = -1;
}

// It does nothing with the step, and nothing that was found calls it.
// FUNCTION: SPEL 0x0040df10
void MakeScanStep()
{
    ClearScanStep step;
}

// FUNCTION: SPEL 0x0040df20
void AiWay::ResetWay(int record)
{
    m_waypoint = -1;
    int object;
    if (record < g_opponentCount)
        object = g_aiRecords[record].m_object;
    else
        object = g_playerObject;
    m_chunk = g_objects[object].m_chunk;
    m_previousChunk = -1;
    m_lapTrigger = 0;
    m_maxSpeed = 0.0f;
}

// Keeps how many chunks the car of a record has driven.
// FUNCTION: SPEL 0x0040df70
void UpdateChunksDriven(int record)
{
    if (g_objects[g_aiRecords[record].m_object].m_chunk == g_aiRecords[record].m_chunk)
        return;
    g_aiRecords[record].m_previousChunk = g_aiRecords[record].m_chunk;
    g_aiRecords[record].m_chunk = g_objects[g_aiRecords[record].m_object].m_chunk;
    if (g_aiRecords[record].m_stateTime >= 0.0f)
        g_aiRecords[record].m_stateTime = 0.0f;
    if (record < OPPONENT_COUNT)
    {
        if (IsMovedForward(g_aiRecords[record].m_chunk, g_aiRecords[record].m_previousChunk) == 1)
            g_aiStates[g_objects[g_racers[record].m_object].m_ai].m_chunksDriven +=
                ChunkDistance(g_aiRecords[record].m_previousChunk, g_aiRecords[record].m_chunk);
        else
            g_aiStates[g_objects[g_racers[record].m_object].m_ai].m_chunksDriven -=
                ChunkDistance(g_aiRecords[record].m_previousChunk, g_aiRecords[record].m_chunk);
    }
}

// The waypoint that a link leads to, or -1. With check also when somebody there is too slow.
// FUNCTION: SPEL 0x0040e0b0
int GetFreeLink(int object, int waypoint, int link, bool check)
{
    if (waypoint < 0)
        FatalError("(%s):%d A illegal waypoint (%d) was given as entry point", SOURCE, 361, waypoint);
    int next = GetWaypointLink(waypoint, link);
    if (next < 0)
        return -1;
    if (check)
    {
        int count = g_waypoints[next].m_objectCount;
        if (count)
        {
            for (int i = 0; i < count; i++)
            {
                int other = g_waypoints[next].GetObject(i);
                if (g_objects[object].m_speed + 5.0f > g_objects[other].m_speed)
                    return -1;
            }
        }
    }
    return next;
}

// Where to start: another lane of the chunk when the waypoint is of type 2.
// FUNCTION: SPEL 0x0040e170
int GetStartWaypoint(int object, int waypoint)
{
    if (g_waypoints[waypoint].m_type == 2)
    {
        int count;
        if (!g_objects[object].m_isOpposite)
            count = g_chunks[g_objects[object].m_chunk].m_laneCount;
        else
            count = g_chunks[g_objects[object].m_chunk].m_oppositeLaneCount;
        for (int i = 0; i < count; i++)
        {
            int start =
                GetLaneWaypoint(g_objects[object].m_chunk, i, g_objects[object].m_isOpposite);
            if (g_waypoints[start].m_type != 2)
                return start;
        }
    }
    return waypoint;
}

// Which paths are free: a slower object in front closes the one ahead, an object beside the car closes
// the two on that side. Only the objects at the car's own waypoint count.
// FUNCTION: SPEL 0x0040e220
void FindPaths(int object)
{
    int slower = 0;
    int onRight = 0;
    int onLeft = 0;
    int waypoint = FindNearestWaypoint(object, g_objects[object].m_isOpposite);
    waypoint = GetStartWaypoint(object, waypoint);
    int count = g_waypoints[waypoint].m_objectCount;
    int i;
    for (i = 0; i < count; i++)
    {
        int other = g_waypoints[waypoint].GetObject(i);
        if (other != object)
        {
            int bearing = GetBearing(object, g_objectTypes[g_objects[other].m_type].m_position);
            if (bearing >= 0x200 && bearing <= 0xe00)
            {
                if (bearing >= 0x180 && bearing < 0x600)
                    onLeft++;
                else if (bearing > 0xa00 && bearing <= 0xe80)
                    onRight++;
            }
            else if (g_objects[other].m_speed < g_objects[object].m_speed)
                slower++;
        }
    }
    for (i = 0; i < PATH_OPTION_COUNT; i++)
        g_pathOptions[i].Reset();
    if (slower)
        g_pathOptions[2].m_isUsable = false;
    if (onRight)
    {
        g_pathOptions[0].m_isUsable = false;
        g_pathOptions[1].m_isUsable = false;
    }
    if (onLeft)
    {
        g_pathOptions[3].m_isUsable = false;
        g_pathOptions[4].m_isUsable = false;
    }
}

// Which path leads where, and how fast the slowest car on it drives.
// FUNCTION: SPEL 0x0040e3a0
void RatePaths(int object)
{
    int start = GetStartWaypoint(object, FindNearestWaypoint(object, g_objects[object].m_isOpposite));
    float speed;
    int waypoint;
    int next = GetWaypointLink(start, 0);
    if (next != -1)
    {
        speed = GetSlowestSpeed(object, next);
        if (speed < g_pathOptions[0].m_speed)
        {
            g_pathOptions[0].m_speed = speed;
            g_pathOptions[1].m_speed = speed;
        }
        waypoint = next;
        next = GetWaypointLink(waypoint, 0);
        if (next != -1)
        {
            speed = GetSlowestSpeed(object, next);
            if (speed < g_pathOptions[0].m_speed)
                g_pathOptions[0].m_speed = speed;
            g_pathOptions[0].m_waypoint = next;
        }
        else
            g_pathOptions[0].m_isUsable = false;
        next = GetWaypointLink(waypoint, 1);
        if (next != -1)
        {
            speed = GetSlowestSpeed(object, next);
            if (speed < g_pathOptions[1].m_speed)
                g_pathOptions[1].m_speed = speed;
            g_pathOptions[1].m_waypoint = next;
        }
        else
            g_pathOptions[1].m_isUsable = false;
    }
    else
    {
        g_pathOptions[0].m_isUsable = false;
        g_pathOptions[1].m_isUsable = false;
    }
    next = GetWaypointLink(start, 2);
    if (next != -1)
    {
        speed = GetSlowestSpeed(object, next);
        if (speed < g_pathOptions[3].m_speed)
        {
            g_pathOptions[3].m_speed = speed;
            g_pathOptions[4].m_speed = speed;
        }
        waypoint = next;
        next = GetWaypointLink(waypoint, 1);
        if (next != -1)
        {
            speed = GetSlowestSpeed(object, next);
            if (speed < g_pathOptions[3].m_speed)
                g_pathOptions[3].m_speed = speed;
            g_pathOptions[3].m_waypoint = next;
        }
        else
            g_pathOptions[3].m_isUsable = false;
        next = GetWaypointLink(waypoint, 2);
        if (next != -1)
        {
            speed = GetSlowestSpeed(object, next);
            if (speed < g_pathOptions[4].m_speed)
                g_pathOptions[4].m_speed = speed;
            g_pathOptions[4].m_waypoint = next;
        }
        else
            g_pathOptions[4].m_isUsable = false;
    }
    else
    {
        g_pathOptions[3].m_isUsable = false;
        g_pathOptions[4].m_isUsable = false;
    }
    next = GetWaypointLink(start, 1);
    if (next != -1)
    {
        speed = GetSlowestSpeed(object, next);
        if (speed < g_pathOptions[2].m_speed)
            g_pathOptions[2].m_speed = speed;
        waypoint = next;
        next = GetWaypointLink(waypoint, 1);
        if (next != -1)
        {
            speed = GetSlowestSpeed(object, next);
            if (speed < g_pathOptions[2].m_speed)
                g_pathOptions[2].m_speed = speed;
            g_pathOptions[2].m_waypoint = next;
        }
        else
            g_pathOptions[2].m_isUsable = false;
        if (!g_pathOptions[1].m_isUsable)
        {
            next = GetWaypointLink(waypoint, 0);
            if (next != -1)
            {
                speed = GetSlowestSpeed(object, next);
                if (speed < g_pathOptions[1].m_speed)
                    g_pathOptions[1].m_speed = speed;
                g_pathOptions[1].m_waypoint = next;
                g_pathOptions[1].m_isUsable = true;
            }
        }
        if (!g_pathOptions[3].m_isUsable)
        {
            next = GetWaypointLink(waypoint, 2);
            if (next != -1)
            {
                speed = GetSlowestSpeed(object, next);
                if (speed < g_pathOptions[3].m_speed)
                    g_pathOptions[3].m_speed = speed;
                g_pathOptions[3].m_waypoint = next;
                g_pathOptions[3].m_isUsable = true;
            }
        }
    }
    else
        g_pathOptions[2].m_isUsable = false;
    for (int i = 0; i < PATH_OPTION_COUNT; i++)
    {
        if (g_pathOptions[i].m_waypoint != -1)
        {
            speed = GetSlowestTraffic(g_pathOptions[i].m_waypoint);
            if (speed < g_pathOptions[i].m_speed)
                g_pathOptions[i].m_speed = speed;
        }
    }
}

// When no path is usable: makes the first one lead ahead, or else to the right or the left.
// FUNCTION: SPEL 0x0040e6e0
void FindWayOut(int object)
{
    int start = GetStartWaypoint(object, FindNearestWaypoint(object, g_objects[object].m_isOpposite));
    g_pathOptions[0].m_isUsable = true;
    g_pathOptions[0].m_speed = FLT_MAX;
    int next = GetWaypointLink(start, 1);
    if (next == -1)
    {
        next = GetWaypointLink(start, 0);
        if (next == -1)
        {
            next = GetWaypointLink(start, 2);
            if (next == -1)
                FatalError("%s:%d Waypoint %d near chunk %d has no successor", SOURCE, 826, start, g_objects[object].m_chunk);
        }
    }
    float speed = GetSlowestSpeed(object, next);
    if (speed < g_pathOptions[0].m_speed)
        g_pathOptions[0].m_speed = speed;
    int last = GetWaypointLink(next, 1);
    if (last == -1)
    {
        last = GetWaypointLink(next, 0);
        if (last == -1)
        {
            last = GetWaypointLink(next, 2);
            if (last == -1)
                FatalError("%s:%d Waypoint %d near chunk %d has no successor", SOURCE, 849, next, g_objects[object].m_chunk);
        }
    }
    speed = GetSlowestSpeed(object, last);
    if (speed < g_pathOptions[0].m_speed)
        g_pathOptions[0].m_speed = speed;
    g_pathOptions[0].m_waypoint = last;
}

// The first path in the order of the lane that the car prefers on which nobody is slower, or else
// the fastest one.
// FUNCTION: SPEL 0x0040e830
int PickPath(int record)
{
    int order[3][PATH_OPTION_COUNT] = {{2, 1, 0, 3, 4}, {1, 2, 0, 3, 4}, {3, 2, 4, 0, 1}};
    int object = g_aiRecords[record].m_object;
    int preference = g_aiRecords[record].m_lanePreference;
    int i;
    for (i = 0; i < PATH_OPTION_COUNT; i++)
    {
        if (g_pathOptions[i].m_speed > g_objects[object].m_speed && g_pathOptions[i].m_isUsable == true)
        {
            g_pathOptions[i].m_speed = FLT_MAX;
            if (g_waypoints[g_pathOptions[i].m_waypoint].m_flags & 4)
                g_pathOptions[i].m_speed = FLT_MAX / 2;
        }
    }
    int chosen;
    for (i = 0, chosen = -1; i < PATH_OPTION_COUNT; i++)
    {
        int path = order[preference][i];
        if (g_pathOptions[path].m_speed == FLT_MAX && g_pathOptions[path].m_isUsable == true)
        {
            chosen = path;
            i = PATH_OPTION_COUNT;
        }
    }
    if (chosen == -1)
    {
        float best = FLT_MIN;
        int fastest = -1;
        for (i = 0; i < PATH_OPTION_COUNT; i++)
        {
            int path = order[preference][i];
            if (g_pathOptions[path].m_speed > best && g_pathOptions[path].m_isUsable == true)
            {
                best = g_pathOptions[path].m_speed;
                fastest = path;
            }
        }
        if (fastest == -1)
        {
            fastest = 0;
            FindWayOut(object);
        }
        chosen = fastest;
    }
    return chosen;
}

// FUNCTION: SPEL 0x0040e990
int ChoosePath(int record)
{
    int object = g_aiRecords[record].m_object;
    FindPaths(object);
    RatePaths(object);
    return PickPath(record);
}

// The waypoint six links ahead.
// FUNCTION: SPEL 0x0040e9c0
int LookAhead(int object)
{
    int waypoint = GetStartWaypoint(object, FindNearestWaypoint(object, g_objects[object].m_isOpposite));
    for (int i = 0; i < 6; i++)
    {
        int next = GetWaypointLink(waypoint, 1);
        if (next == -1)
        {
            next = GetWaypointLink(waypoint, 0);
            if (next == -1)
            {
                next = GetWaypointLink(waypoint, 2);
                if (next == -1)
                    FatalError("%s:%d Waypoint %d near chunk %d has no successor", SOURCE, 1045,
                               waypoint, g_objects[object].m_chunk);
            }
        }
        waypoint = next;
    }
    return waypoint;
}

// The speed of the slowest traffic ahead. It never moves on, so it looks at the same waypoint six
// times.
// FUNCTION: SPEL 0x0040ea60
float GetSlowestAhead(int waypoint)
{
    float slowest = FLT_MAX;
    for (int i = 0; i < 6; i++)
    {
        int next = GetWaypointLink(waypoint, 1);
        if (next == -1)
        {
            next = GetWaypointLink(waypoint, 0);
            if (next == -1)
            {
                next = GetWaypointLink(waypoint, 2);
                if (next == -1)
                    FatalError("%s:%d Waypoint %d has no successor", SOURCE, 1093, waypoint);
            }
        }
        float speed = GetSlowestTraffic(waypoint);
        if (speed < slowest)
            slowest = speed;
    }
    return slowest;
}

// Looks for free waypoints ahead, up to the depth: first on the side of the lane of the target (or straight
// ahead), then on the other two, and a step back where all three are taken. Puts the second and the fourth
// place of that way in position and nextPosition and returns the first waypoint. When there is no free way,
// it follows the links two steps, taken or not, and gives -1 with the first place when they end there.
// FUNCTION: SPEL 0x0040eaf0
int ScanPath(int record, int way, int depth, int waypoint, float* position, float* nextPosition)
{
    int index = 0;
    ScanStep steps[25];
    int first, second, third;
    int chunk;
    int next;
    int lanes, oppositeLanes;
    Vector3 place, corner;
    if (depth > 25)
        return -2;
    if (waypoint < 0)
        FatalError("Illegal waypoint %d. Function ScanPath: %d", waypoint, 1149);
    for (int i = 0; i < depth; i++)
    {
        steps[i].m_isTried[0] = false;
        steps[i].m_isTried[1] = false;
        steps[i].m_isTried[2] = false;
        steps[i].m_waypoint = -1;
    }
    int roadChunk = g_chunkOrder[g_objects[g_aiRecords[record].m_object].m_chunk];
    while (index < depth)
    {
        steps[index].m_waypoint = waypoint;
        if (record < AI_RECORD_COUNT)
            chunk = g_objects[g_aiRecords[record].m_object].m_chunk;
        if (record < OPPONENT_COUNT)
        {
            switch (g_aiRecords[record].m_state)
            {
            case 0:
            case 3:
                first = 1;
                second = 2;
                third = 0;
                break;
            case 4:
            case 20:
            case 21:
            {
                int target = g_aiRecords[record].m_target;
                int laneChunk = g_objects[target].m_chunk;
                int laneWaypoint = g_objects[target].m_waypoint;
                int targetLane = GetLane(laneChunk, laneWaypoint);
                laneChunk = chunk;
                laneWaypoint = g_objects[g_aiRecords[record].m_object].m_waypoint;
                int lane = GetLane(laneChunk, laneWaypoint);
                if (targetLane > lane)
                {
                    first = 0;
                    second = 1;
                    third = 2;
                }
                else if (targetLane < lane)
                {
                    first = 2;
                    second = 1;
                    third = 0;
                }
                else
                {
                    first = 1;
                    second = 2;
                    third = 0;
                }
                break;
            }
            default:
                first = 1;
                second = 2;
                third = 0;
                break;
            }
        }
        bool isFree = false;
        if (!steps[index].m_isTried[0])
        {
            next = GetWayLink(way, waypoint, first);
            steps[index].m_isTried[0] = true;
            if (next >= 0 && GetWaypointObjects(next, g_objectsAhead) == 0)
                isFree = true;
        }
        if (!isFree)
        {
            while (true)
            {
                if (!steps[index].m_isTried[1])
                {
                    int found = GetWayLink(way, waypoint, second);
                    steps[index].m_isTried[1] = true;
                    if (found >= 0 && GetWaypointObjects(found, g_objectsAhead) == 0)
                    {
                        waypoint = found;
                        index++;
                        steps[index].m_isTried[0] = false;
                        steps[index].m_isTried[2] = false;
                        steps[index].m_isTried[1] = false;
                        steps[index].m_waypoint = found;
                        break;
                    }
                }
                if (!steps[index].m_isTried[2])
                {
                    int found = GetWayLink(way, waypoint, third);
                    steps[index].m_isTried[2] = true;
                    if (found >= 0 && GetWaypointObjects(found, g_objectsAhead) == 0)
                    {
                        waypoint = found;
                        index++;
                        steps[index].m_isTried[0] = false;
                        steps[index].m_isTried[2] = false;
                        steps[index].m_isTried[1] = false;
                        steps[index].m_waypoint = found;
                        break;
                    }
                }
                if (index == 0)
                {
                    int last = steps[0].m_waypoint;
                    next = GetWayLink(way, last, first);
                    if (next < 0)
                    {
                        next = GetWayLink(way, last, second);
                        if (next < 0)
                            next = GetWayLink(way, last, third);
                    }
                    if (next >= 0)
                    {
                        GetWaypointPosition(next, &corner);
                        last = next;
                        next = GetWayLink(way, last, first);
                        if (next < 0)
                        {
                            next = GetWayLink(way, last, second);
                            if (next < 0)
                                next = GetWayLink(way, last, third);
                        }
                        if (next > 0)
                        {
                            GetWaypointPosition(next, &place);
                            position[0] = place.x;
                            position[2] = place.z;
                            GetLaneCounts(roadChunk, &lanes, &oppositeLanes);
                            if (oppositeLanes == 1)
                            {
                                // The second part takes the height, and the angle is in steps of the
                                // table of sines instead of radians. The cast is needed for the match.
                                float x = (position[0] - corner.x) / 2.15f;
                                float z = (position[1] - corner.y) / 2.15f;
                                position[0] += x * cos(1024.0) - z * sin(1024.0);
                                position[2] += (float)(z * cos(1024.0) + x * sin(1024.0));
                                nextPosition[0] = position[0];
                                nextPosition[2] = position[2];
                            }
                            return next;
                        }
                        GetWaypointPosition(last, &place);
                        position[0] = place.x;
                        position[2] = place.z;
                        return -1;
                    }
                    if (last > 0)
                    {
                        GetWaypointPosition(last, &place);
                        position[0] = place.x;
                        position[2] = place.z;
                        return -1;
                    }
                    FatalError("Invalid waypoint: %d File: %s Line: %d", last, SOURCE, 1398);
                    return -1;
                }
                index--;
                waypoint = steps[index].m_waypoint;
            }
        }
        else
        {
            waypoint = next;
            index++;
            steps[index].m_isTried[0] = false;
            steps[index].m_isTried[2] = false;
            steps[index].m_isTried[1] = false;
        }
    }
    if (steps[2].m_waypoint < 0 || steps[4].m_waypoint < 0 || steps[1].m_waypoint < 0)
        FatalError("(%s):%d Illegal waypoint in ScanPath", SOURCE, 1426);
    GetWaypointPosition(steps[2].m_waypoint, &place);
    position[0] = place.x;
    position[2] = place.z;
    GetWaypointPosition(steps[4].m_waypoint, &place);
    nextPosition[0] = place.x;
    nextPosition[2] = place.z;
    return steps[1].m_waypoint;
}

// Whether a slower object is in front on the waypoint. The height gets the z, and the z is never
// filled in.
// FUNCTION: SPEL 0x0040f010
int IsSlowerAhead(int waypoint, int object)
{
    Vector3 position;
    int count = GetWaypointObjects(waypoint, g_objectsAhead);
    if (count > 0)
    {
        for (int i = 0; i < count; i++)
        {
            int other = g_objectsAhead[i];
            if (other != object)
            {
                position.x = g_objectTypes[g_objects[other].m_type].m_position.x;
                position.y = g_objectTypes[g_objects[other].m_type].m_position.z;
                int bearing = GetBearing(object, position);
                if ((bearing < 512 || bearing > 3584) && g_objects[object].m_speed > g_objects[g_objectsAhead[i]].m_speed)
                    return 1;
            }
        }
    }
    return 0;
}

// Goes on to state 10 when the target has moved for more than 2 seconds.
// FUNCTION: SPEL 0x0040f110
void WaitForTarget(int record)
{
    if (g_objects[g_aiRecords[record].m_target].m_speed >= 3.0f)
    {
        if (g_aiRecords[record].m_stateTime > 2.0f)
        {
            g_aiRecords[record].m_state = 10;
            g_aiRecords[record].m_stateTime = 0.0f;
        }
        else
        {
            g_aiRecords[record].m_stateTime += g_timing.GetElapsed();
        }
    }
}

// FUNCTION: SPEL 0x0040f190
void DriveRacerNormally(int record)
{
    DriveRacer(record);
}

// Drives where the way of the target goes.
// FUNCTION: SPEL 0x0040f1a0
void FollowWayOfTarget(int record)
{
    float position[3], nextPosition[3];
    int way = AddWay(g_aiRecords[record].m_target, 1, g_aiRecords[record].m_waypoint, 5, 3);
    if (way < 0)
        FatalError("Could not initialize the world mapper: Error value %d", way);
    int start = GetWayWaypoint(way);
    int old = g_aiRecords[record].m_waypoint;
    g_aiRecords[record].m_waypoint = ScanPath(record, way, 5, start, position, nextPosition);
    if (g_aiRecords[record].m_waypoint > -1)
        HoldSpeed(record, nextPosition);
    else
    {
        g_aiRecords[record].m_brake = 0.0f;
        g_aiRecords[record].m_throttle = 0.0f;
        g_aiRecords[record].m_waypoint = old;
    }
    g_aiRecords[record].m_timer += g_timing.GetElapsed();
    RemoveWay(way);
}

// Steers further and further to one side without throttle or brake.
// FUNCTION: SPEL 0x0040f280
void RollToStop(int record)
{
    g_aiRecords[record].m_isHandbrakeOn = 1;
    g_aiRecords[record].m_steer += g_timing.GetElapsed() * 75.0f;
    if (g_aiRecords[record].m_steer > 100.0f)
        g_aiRecords[record].m_steer = 100.0f;
    g_aiRecords[record].m_throttle = 0.0f;
    g_aiRecords[record].m_brake = 0.0f;
    SteerWhileSliding(record);
    PutOnGround(g_aiRecords[record].m_object);
    PitchCar(g_aiRecords[record].m_object);
    RollCar(g_aiRecords[record].m_object);
}

// FUNCTION: SPEL 0x0040f310
int IsTargetBehind(int record)
{
    int object = g_aiRecords[record].m_object;
    int target = g_aiRecords[record].m_target;
    float position[3];
    position[0] = g_objectTypes[g_objects[target].m_type].m_position.x;
    position[1] = g_objectTypes[g_objects[target].m_type].m_position.y;
    position[2] = g_objectTypes[g_objects[target].m_type].m_position.z;
    int bearing = GetBearing(object, position);
    if (bearing > 1800 && bearing < 2200)
        return 1;
    return 0;
}

// Drives on, but brakes when it is faster than the target or has it right behind.
// FUNCTION: SPEL 0x0040f3a0
void StayWithTarget(int record)
{
    float position[3], nextPosition[3];
    int way = AddWay(g_aiRecords[record].m_object, 1, g_aiRecords[record].m_waypoint, 5, 3);
    if (way < 0)
        FatalError("Could not initialize the world mapper: Error value %d", way);
    int start = g_objects[g_aiRecords[record].m_object].m_waypoint;
    int old = g_aiRecords[record].m_waypoint;
    g_aiRecords[record].m_waypoint = ScanPath(record, way, 5, start, position, nextPosition);
    if (g_aiRecords[record].m_waypoint > -1)
    {
        if (g_objects[g_aiRecords[record].m_target].m_speed < g_objects[g_aiRecords[record].m_object].m_speed)
        {
            g_aiRecords[record].m_brake = 50.0f;
            g_aiRecords[record].m_throttle = 0.0f;
            RemoveWay(way);
            return;
        }
        HoldSpeed(record, nextPosition);
        if (IsTargetBehind(record))
        {
            g_aiRecords[record].m_brake = 100.0f;
            RemoveWay(way);
            return;
        }
    }
    else
    {
        g_aiRecords[record].m_brake = 0.0f;
        g_aiRecords[record].m_throttle = 0.0f;
        g_aiRecords[record].m_waypoint = old;
    }
    RemoveWay(way);
}

// 1 when the car faces the way that the waypoints go, -1 when it faces the other way.
// FUNCTION: SPEL 0x0040f500
int GetWaypointDirection(int object, int waypoint)
{
    int isBehind = 0;
    if (waypoint < 0)
        return 1;
    int next = g_waypoints[waypoint].m_ahead;
    if (next < 0)
    {
        next = g_waypoints[waypoint].m_left;
        if (next < 0)
        {
            next = g_waypoints[waypoint].m_right;
            if (next < 0)
            {
                next = g_waypoints[waypoint].m_behind;
                if (next < 0)
                    return 1;
                isBehind = 1;
            }
        }
    }
    Vector3 position;
    GetWaypointPosition(next, &position);
    int bearing = GetBearing(object, position);
    if (isBehind)
    {
        bearing -= 2048;
        if (bearing < 0)
            bearing += 4096;
    }
    if (bearing < 1024 || bearing > 3072)
        return 1;
    return -1;
}

// The same as RollToStop, for another state.
// FUNCTION: SPEL 0x0040f5a0
void RollAndTurn(int record)
{
    g_aiRecords[record].m_isHandbrakeOn = 1;
    g_aiRecords[record].m_steer += g_timing.GetElapsed() * 75.0f;
    if (g_aiRecords[record].m_steer > 100.0f)
        g_aiRecords[record].m_steer = 100.0f;
    g_aiRecords[record].m_throttle = 0.0f;
    g_aiRecords[record].m_brake = 0.0f;
    SteerWhileSliding(record);
    PutOnGround(g_aiRecords[record].m_object);
    PitchCar(g_aiRecords[record].m_object);
    RollCar(g_aiRecords[record].m_object);
}

// Drives along a path. At its last point the car of a path of type 8 goes to state 14.
// FUNCTION: SPEL 0x0040f630
void FollowPath(int record)
{
    float x = g_paths[FindPath(g_aiRecords[record].m_path)].m_points[g_aiRecords[record].m_waypoint].m_x -
              GetObjectType(g_aiRecords[record].m_object).m_position.x;
    float z = g_paths[FindPath(g_aiRecords[record].m_path)].m_points[g_aiRecords[record].m_waypoint].m_z -
              GetObjectType(g_aiRecords[record].m_object).m_position.z;
    float distance = (float)sqrt(x * x + z * z);
    if (distance > g_pathDistance && distance < 75.0f)
    {
        g_pathDistance = FLT_MAX;
        g_aiRecords[record].m_waypoint++;
        if (g_aiRecords[record].m_waypoint == g_paths[FindPath(g_aiRecords[record].m_path)].m_pointCount)
        {
            g_aiRecords[record].m_waypoint = -1;
            if (g_paths[FindPath(g_aiRecords[record].m_path)].m_type == 8)
                g_aiRecords[record].m_state = 14;
            else
                g_aiRecords[record].m_state = 3;
        }
    }
    g_pathDistance = distance;
    float position[3];
    position[0] = g_paths[FindPath(g_aiRecords[record].m_path)].m_points[g_aiRecords[record].m_waypoint].m_x;
    position[1] = g_paths[FindPath(g_aiRecords[record].m_path)].m_points[g_aiRecords[record].m_waypoint].m_y;
    position[2] = g_paths[FindPath(g_aiRecords[record].m_path)].m_points[g_aiRecords[record].m_waypoint].m_z;
    if (g_paths[FindPath(g_aiRecords[record].m_path)].m_type == 8 &&
        g_aiRecords[record].m_waypoint == g_paths[FindPath(g_aiRecords[record].m_path)].m_pointCount - 1)
    {
        g_aiRecords[record].m_steer = 0.0f;
        g_aiRecords[record].m_brake = 0.0f;
        g_aiRecords[record].m_throttle = 0.0f;
        g_aiRecords[record].m_isHandbrakeOn = 1;
        return;
    }
    HoldSpeed(record, position);
}

// SYNTHETIC: SPEL 0x0040f8c0
// $CRT_CPP_Initializer
