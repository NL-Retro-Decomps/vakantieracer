// The map with the waypoints. Original file: RED\Engine\prog\rd_drmap.cpp. The names are ours.
#include <stdio.h>

#include "../dxdraw/initlib.h"
#include "object.h"
#include "rd_drmap.h"
#include "waypoint.h"

#define SOURCE "D:\\Work\\RED\\Engine\\prog\\rd_drmap.cpp"

FILE* OpenFileForReading(const char* name); // 0x004935d0
void CloseFile(FILE* file);                 // 0x00493740

// GLOBAL: SPEL 0x00565aa0
// g_waypointArray
T_ARRAY<Waypoint> g_waypointArray("g_driver_map", "c_waypoint");

inline int AddWaypoint(int flags, int type, Vector3 position, int unk0x14, int behind, int unk0x18, int unk0x1c)
{
    int waypoint = g_waypointArray.New();
    Log("Loaded type %d and trigger: %d on waypoint %d\n", flags, type, waypoint);
    Waypoint* added = &g_waypoints[waypoint];
    added->m_flags = flags;
    added->m_type = type;
    added->m_position = position;
    added->m_unk0x18 = unk0x18;
    added->m_unk0x1c = unk0x1c;
    added->m_behind = behind;
    added->m_unk0x14 = unk0x14;
    return waypoint;
}

// FUNCTION: SPEL 0x00477a50
void LoadWaypoints(const char* path)
{
    FILE* file = OpenFileForReading(path);
    if (!file)
        FatalError("%s(%d) - File open failed for file %s.\n", SOURCE, 73, path);
    int count;
    fread(&count, 4, 1, file);
    g_waypointArray.Allocate(count);
    for (int i = 0; i < count; i++)
    {
        int flags;
        int type;
        Vector3 position;
        int unk0x14;
        int unk0x1c;
        int unk0x18;
        int behind;
        fread(&flags, 4, 1, file);
        fread(&type, 4, 1, file);
        fread(&position.x, 4, 1, file);
        fread(&position.y, 4, 1, file);
        fread(&position.z, 4, 1, file);
        fread(&unk0x14, 4, 1, file);
        fread(&unk0x1c, 4, 1, file);
        fread(&unk0x18, 4, 1, file);
        fread(&behind, 4, 1, file);
        AddWaypoint(flags, type, position, unk0x14, behind, unk0x18, unk0x1c);
    }
    CloseFile(file);
}

// The waypoint of its chunk that is nearest to an object. Side 0 are the lanes along the chunks, side 1 the opposite
// ones and -1 both.
// FUNCTION: SPEL 0x00477ca0
int FindNearestWaypoint(int object, int side)
{
    float distance;
    Vector3 place, difference;
    int nearest = -1;
    float closest = 3.4e38f;
    Log("\nObject = %d, Side = %d.\n", object, side);
    if (side != 1 && side != 0 && side != -1)
        FatalError("%s(%d): Illegal side %d.\n", SOURCE, 129, side);
    int chunk = g_objects[object].m_chunk;
    Vector3 position = g_objectTypes[g_objects[object].m_type].m_position;
    Log("Chunk = %d, Position = (%f,%f,%f).\n", chunk, position.x, position.y, position.z);
    if (side == 1 || side == -1)
    {
        Log("%d waypoints on the RIGHT.\n", g_chunks[chunk].m_oppositeLaneCount);
        for (int i = 0; i < g_chunks[chunk].m_oppositeLaneCount; i++)
        {
            Log("Checking index %d.\n", i);
            int waypoint = g_chunks[chunk].m_oppositeLanes[i];
            Log("Waypoint %d found.\n", waypoint);
            place = g_waypoints[waypoint].m_position;
            Log("WP Position = (%f,%f,%f).\n", place.x, place.y, place.z);
            difference = place - position;
            Log("Difference = (%f,%f,%f).\n", difference.x, difference.y, difference.z);
            distance = (float)sqrt(difference.x * difference.x + difference.y * difference.y +
                                   difference.z * difference.z);
            Log("Distance = %f.\n", distance);
            Log("Closest = %f.\n", closest);
            if (distance < closest)
            {
                nearest = waypoint;
                closest = distance;
                Log("Setting closest wp index to %d, and distance to %f.\n", waypoint, distance);
            }
        }
    }
    if (side == 0 || side == -1)
    {
        Log("%d waypoints on the LEFT.\n", g_chunks[chunk].m_laneCount);
        for (int i = 0; i < g_chunks[chunk].m_laneCount; i++)
        {
            Log("Checking index %d.\n", i);
            int waypoint = g_chunks[chunk].m_lanes[i];
            Log("Waypoint %d found.\n", waypoint);
            place = g_waypoints[waypoint].m_position;
            Log("WP Position = (%f,%f,%f).\n", place.x, place.y, place.z);
            difference = place - position;
            Log("Difference = (%f,%f,%f).\n", difference.x, difference.y, difference.z);
            distance = (float)sqrt(difference.x * difference.x + difference.y * difference.y +
                                   difference.z * difference.z);
            Log("Distance = %f.\n", distance);
            Log("Closest = %f.\n", closest);
            if (distance < closest)
            {
                nearest = waypoint;
                closest = distance;
                Log("Setting closest wp index to %d, and distance to %f.\n", waypoint, distance);
            }
        }
    }
    Log("Return WP index %d.\n", nearest);
    return nearest;
}

// FUNCTION: SPEL 0x00478100
Waypoint::Waypoint()
{
    m_flags = -1;
    m_type = -1;
    m_position.x = 0.0f;
    m_position.y = 0.0f;
    m_position.z = 0.0f;
    for (int i = 0; i < 10; i++)
        m_objects[i] = -1;
    m_objectCount = 0;
    m_unk0x14 = -1;
    m_unk0x18 = -1;
    m_unk0x1c = -1;
    m_behind = -1;
}

// FUNCTION: SPEL 0x00478140
int Waypoint::GetObject(int index)
{
    if (index < 0 || index > 10)
        FatalError("%s(%d) - obstacle (%d) waypoint overflow (max %d)\n", SOURCE, 237, index, 10);
    return m_objects[index];
}

// FUNCTION: SPEL 0x00478180
void Waypoint::AddObject(int object)
{
    if (m_objectCount == 10)
        return;
    Log("adding object: %d to list.\n", object);
    m_objects[m_objectCount] = object;
    m_objectCount++;
}

// The ones up to 0x00478560 lie between rd_drmap.cpp and Rd_chunk.cpp, so the file is a guess.
// FUNCTION: SPEL 0x004781b0
void Waypoint::RemoveObject(int object)
{
    int found = -1;
    Log("clear object: %d from list.\n", object);
    if (m_objectCount == 0)
        return;
    Log("search for object\n");
    int i;
    for (i = 0; i < 10; i++)
    {
        Log("%d,", m_objects[i]);
        if (m_objects[i] == object)
        {
            found = i;
            break;
        }
    }
    Log("\n");
    if (found == -1)
        return;
    Log("found object in list: index %d.\n", found);
    for (i = found; i < 9; i++)
        m_objects[i] = m_objects[i + 1];
    Log("clearing last in list %d.\n", i);
    m_objects[i] = -1;
    m_objectCount--;
}

// TEMPLATE: SPEL 0x00478270
// T_ARRAY<Waypoint>::Allocate

// SYNTHETIC: SPEL 0x004783d0
// $CRT_CPP_Initializer
