// The interface between the game and the engine. Original file: RED\Engine\prog\Ifc_main.cpp. The names
// are ours. The functions before 0x00476bb0 lie between obj_main.CPP and it, and the ones from
// 0x004773a0 on between it and tmg_main.cpp, so for these the file is a guess.
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

#include "../dxdraw/initlib.h"
#include "d3dutils.h"
#include "ifc_main.h"
#include "math3d.h"
#include "obj_main.h"
#include "object.h"
#include "rd_drmap.h"
#include "rd_main.h"
#include "waypoint.h"

#define SOURCE "D:\\Work\\RED\\Engine\\prog\\Ifc_main.cpp"

const int HANDLER_COUNT = 256;

// The messages below call these static handlers.
struct StaticHandler
{
    int (*m_handler)(int object);
    int (*m_collisionHandler)(int object);
};

void SetLog(int target, int enabled); // 0x00491450
void CloseDirectDraw();               // 0x00491510
int HandleMessages();                 // 0x0049ae00

extern HWND g_window; // 0x0058b46c

// GLOBAL: SPEL 0x00563dd8
MovingObject g_movingObjects[MOVING_OBJECT_COUNT] = {0};

// The function of each trigger. The check below lets 256 through as well.
// GLOBAL: SPEL 0x00564d78
void (*g_triggerHandlers[HANDLER_COUNT])(int object) = {0};

// GLOBAL: SPEL 0x00565178
Road g_road;

// What the game adds to the color of the objects.
// GLOBAL: SPEL 0x00565220
float g_addedRed = 0;

// Called for the objects that are drawn. The game sets it to the function that draws their shadow.
// GLOBAL: SPEL 0x00565224
void (*g_drawShadow)(int object) = 0;

// GLOBAL: SPEL 0x00565228
StaticHandler g_staticHandlers[HANDLER_COUNT] = {0};

// GLOBAL: SPEL 0x00565a28
float g_addedGreen = 0;

// GLOBAL: SPEL 0x00565a2c
float g_addedBlue = 0;

// GLOBAL: SPEL 0x00565a30
int g_collisionsOn = 0;

// GLOBAL: SPEL 0x00565a34
int g_engineIsReady = 0;

// GLOBAL: SPEL 0x00565a38
int g_enginePlayer = 0;

// FUNCTION: SPEL 0x004769d0
void ShowError(int isValid, const char* format, ...)
{
    char text[400];
    if (isValid)
        return;
    va_list args;
    va_start(args, format);
    vsprintf(text, format, args);
    SetLog(0, 1);
    Log("%s\n", text);
    ShowWindow(g_window, SW_MINIMIZE);
    while (HandleMessages())
        ;
    MessageBoxEx(0, text, "Assertion failure", MB_ICONHAND | MB_SETFOREGROUND, 0);
    CloseDirectDraw();
    exit(0);
}

// FUNCTION: SPEL 0x00476a60
void SetEngine(int objectCount, int material1, int material2, int material3, int material4)
{
    int i;
    for (i = 0; i < HANDLER_COUNT; i++)
    {
        g_staticHandlers[i].m_handler = 0;
        g_staticHandlers[i].m_collisionHandler = 0;
    }
    memset(g_triggerHandlers, 0, sizeof(g_triggerHandlers));
    g_drawShadow = 0;
    AllocateObjects(objectCount);
    for (i = 0; i < MOVING_OBJECT_COUNT; i++)
        g_movingObjects[i].m_isUsed = 0;
    Log(" settings textures: %d, %d, %d\n", material1, material3, material2);
    g_road.m_roadTexture = material1;
    g_road.m_landTexture = material2;
    g_road.m_railTexture = material3;
    g_road.m_extraTexture = material4;
    g_engineIsReady = 1;
}

// FUNCTION: SPEL 0x00476b00
void SetPlayerObject(int object)
{
    g_enginePlayer = object;
}

// FUNCTION: SPEL 0x00476b10
void SetCollisionDetection(int isOn)
{
    g_collisionsOn = isOn;
}

// FUNCTION: SPEL 0x00476b20
void SetRoadHasOwnTextures(int value)
{
    g_road.m_hasOwnTextures = value;
}

// FUNCTION: SPEL 0x00476b30
void LoadStage(const char* name)
{
    if (!g_engineIsReady)
        FatalError("(rceng_load_etappe) engine not initialised");
    Log(" loading etappe: %s\n", name);
    g_road.Load(name);
}

// FUNCTION: SPEL 0x00476b70
void ReleaseObjects()
{
    DeleteObjects();
}

// FUNCTION: SPEL 0x00476b80
void SetShadowFunction(void (*function)(int object))
{
    g_drawShadow = function;
}

// FUNCTION: SPEL 0x00476b90
void CallShadowFunction(int object)
{
    if (g_drawShadow)
        g_drawShadow(object);
}

// FUNCTION: SPEL 0x00476bb0
void SetStaticHandler(int index, int (*handler)(int object), int (*collisionHandler)(int object))
{
    if (index < 0 || index > HANDLER_COUNT)
        FatalError("(%s):%d Trying to set an illegal static handler: %d", SOURCE, 212, index);
    g_staticHandlers[index].m_handler = handler;
    g_staticHandlers[index].m_collisionHandler = collisionHandler;
}

// The original gives the index and the file the wrong way round.
// FUNCTION: SPEL 0x00476c00
int (*GetStaticHandler(int index))(int object)
{
    if (index < 0 || index > HANDLER_COUNT)
        FatalError("(%s):%d Trying to get an illegal static object handler: %d", index, SOURCE, 227);
    return g_staticHandlers[index].m_handler;
}

// FUNCTION: SPEL 0x00476c40
int (*GetStaticCollisionHandler(int index))(int object)
{
    if (index < 0 || index > HANDLER_COUNT)
        FatalError("(%s):%d Trying to get an illegal static collision handler: %d", SOURCE, 241, index);
    return g_staticHandlers[index].m_collisionHandler;
}

// FUNCTION: SPEL 0x00476c80
void SetTrigger(int index, void (*trigger)(int object))
{
    if (index < 0 || index > HANDLER_COUNT)
        FatalError("(%s):%d Trying to set an illegal trigger handler: %d", SOURCE, 255, index);
    g_triggerHandlers[index] = trigger;
}

// Finds the chunk that the object is on now.
// FUNCTION: SPEL 0x00476cd0
void UpdateChunk(int object)
{
    g_objects[object].m_previousChunk = g_objects[object].m_chunk;
    Object& moved = g_objects[object];
    moved.m_chunk = g_road.FindChunk(moved.m_previousChunk, g_objectTypes[moved.m_type].m_position);
}

// FUNCTION: SPEL 0x00476d40
Vector3 GetLanePosition(int chunk, int lane, int side)
{
    if (chunk < 0 || chunk > g_chunkCount)
        FatalError("(%s):%d Illegal chunk: %d", SOURCE, 313, chunk);
    Vector3 position = g_waypoints[GetLaneWaypoint(chunk, lane, side)].m_position;
    return position;
}

// The first waypoint of a lane. Side 0 are the lanes along the chunks, side 1 the opposite ones.
// FUNCTION: SPEL 0x00476db0
int GetLaneWaypoint(int chunk, int lane, int side)
{
    int waypoint;
    if (chunk < 0 || chunk > g_chunkCount)
        FatalError("(%s):%d Illegal chunk: %d", SOURCE, 334, chunk);
    if (side < 0 || side > 1)
        FatalError("(%s):%d Illegal side: %d", SOURCE, 340, side);
    if (lane < 0)
        FatalError("(%s):%d Illegal lane: %d", SOURCE, 346, lane);
    switch (side)
    {
    case 0:
    {
        int index = g_chunkOrder[chunk];
        if (lane >= g_chunks[index].m_laneCount)
            return 0;
        waypoint = g_chunks[index].m_lanes[lane];
        break;
    }
    case 1:
    {
        int index = g_chunkOrder[chunk];
        if (lane >= g_chunks[index].m_oppositeLaneCount)
            return 0;
        waypoint = g_chunks[index].m_oppositeLanes[lane];
        break;
    }
    }
    return waypoint;
}

// Turns an object along the road, or against it.
// FUNCTION: SPEL 0x00476ec0
void AlignWithRoad(int object, int chunk, int direction)
{
    if (chunk < 0 || chunk > g_chunkCount)
        FatalError("(%s):%d Illegal chunk: %d", SOURCE, 395, chunk);
    if (direction < 0 || direction > 1)
        FatalError("(%s):%d Illegal direction: %d", SOURCE, 401, direction);
    Vector3 along = g_chunks[g_chunkOrder[chunk]].m_direction;
    float length = (float)sqrt(along.x * along.x + along.z * along.z);
    along.x /= length;
    along.z /= length;
    switch (direction)
    {
    case 0:
        g_objectTypes[g_objects[object].m_type].m_angle =
            ((float)atan2(along.z, along.x) - PI * 0.5f) * g_sineScale / TWO_PI + g_sineScale * 0.5f;
        break;
    case 1:
        g_objectTypes[g_objects[object].m_type].m_angle =
            ((float)atan2(along.z, along.x) - PI * 0.5f) * g_sineScale / TWO_PI;
        break;
    }
}

// Turns an object along the slope of its piece of road, unless it has a function of its own for that.
// FUNCTION: SPEL 0x00477020
void HandleObject(int object)
{
    if (g_objects[object].m_handler)
    {
        g_objects[object].m_handler(object);
        return;
    }
    int type = g_objects[object].m_type;
    int chunk = g_objects[object].m_chunk;
    float keep[7];
    keep[0] = g_objectTypes[type].m_matrix._14;
    keep[1] = g_objectTypes[type].m_matrix._24;
    keep[2] = g_objectTypes[type].m_matrix._34;
    keep[3] = g_objectTypes[type].m_matrix._44;
    keep[4] = g_objectTypes[type].m_matrix._43;
    keep[5] = g_objectTypes[type].m_matrix._42;
    keep[6] = g_objectTypes[type].m_matrix._41;
    D3DMATRIX road = g_chunks[g_chunkOrder[chunk]].m_matrix;
    D3DMATRIX& matrix = g_objectTypes[type].m_matrix;
    matrix = MultiplyMatrices(road, matrix);
    g_objectTypes[type].m_matrix._14 = keep[0];
    g_objectTypes[type].m_matrix._24 = keep[1];
    g_objectTypes[type].m_matrix._34 = keep[2];
    g_objectTypes[type].m_matrix._44 = keep[3];
    g_objectTypes[type].m_matrix._43 = keep[4];
    g_objectTypes[type].m_matrix._42 = keep[5];
    g_objectTypes[type].m_matrix._41 = keep[6];
}

// Puts the object on the list of the waypoint that is nearest to it.
// FUNCTION: SPEL 0x00477160
void AddToWaypoint(int object, int unused)
{
    if (g_objects[object].m_chunk == -1 || g_objects[object].m_previousChunk == -1)
        FatalError("(%s):%d Object not placed in a chunk\n", SOURCE, 494);
    int waypoint;
    if (g_objects[object].m_usesBothSides)
        waypoint = FindNearestWaypoint(object, -1);
    else
        waypoint = FindNearestWaypoint(object, g_objects[object].m_isOpposite);
    if (waypoint != -1)
    {
        g_objects[object].m_waypoint = waypoint;
        g_waypoints[waypoint].AddObject(object);
    }
}

// FUNCTION: SPEL 0x004771e0
void RemoveFromWaypoint(int object)
{
    if (g_objects[object].m_waypoint < 0 || g_objects[object].m_waypoint > g_waypointCount)
    {
        Log("Object chunk = %d, type = %d \n", g_objects[object].m_chunk, g_objects[object].m_hasBody);
        FatalError("(%s):%d Illegal waypoint (%d) for object(%d)\n", SOURCE, 527, g_objects[object].m_waypoint, object);
    }
    g_waypoints[g_objects[object].m_waypoint].RemoveObject(object);
}

// Calls the two triggers of a chunk when the object has moved to another one.
// FUNCTION: SPEL 0x00477260
void HandleTriggers(int object)
{
    int first = g_objects[object].m_chunk;
    int last = g_objects[object].m_previousChunk;
    if (first == -1)
        FatalError("(%s):%d Object has illegal chunk index\n", SOURCE, 545);
    if (g_objects[object].m_previousChunk < g_objects[object].m_chunk)
    {
        if (g_objects[object].m_previousChunk == 0 && g_objects[object].m_chunk == g_chunkCount - 1)
        {
            first = 0;
            last = g_objects[object].m_chunk;
        }
        else
        {
            first = g_objects[object].m_chunk;
            last = g_objects[object].m_previousChunk;
        }
    }
    if (g_objects[object].m_previousChunk > g_objects[object].m_chunk)
    {
        if (g_objects[object].m_previousChunk == g_chunkCount - 1 && g_objects[object].m_chunk == 0)
        {
            first = 0;
            last = g_objects[object].m_previousChunk;
        }
        else
        {
            first = g_objects[object].m_previousChunk;
            last = g_objects[object].m_chunk;
        }
    }
    if (first != last)
    {
        int trigger = g_chunks[g_chunkOrder[first]].m_triggers[0];
        if (g_triggerHandlers[trigger])
            g_triggerHandlers[trigger](object);
        trigger = g_chunks[g_chunkOrder[first]].m_triggers[1];
        if (g_triggerHandlers[trigger])
            g_triggerHandlers[trigger](object);
    }
}

inline int FindFreeEntry()
{
    for (int i = 0; i < MOVING_OBJECT_COUNT; i++)
    {
        if (!g_movingObjects[i].m_isUsed)
            return i;
    }
    FatalError("(%s):%d No more free entry's", SOURCE, 615);
    return -1;
}

// FUNCTION: SPEL 0x00477350
void AddMovingObject(int object)
{
    int entry = FindFreeEntry();
    g_movingObjects[entry].m_isUsed = 1;
    g_movingObjects[entry].m_object = object;
}

// Puts a chunk number back into the track, one lap at most. Name guessed.
// FUNCTION: SPEL 0x004773a0
int WrapChunk(int chunk)
{
    int count = g_chunkCount;
    if (chunk >= count)
        chunk -= count;
    if (chunk < 0)
        chunk = count - abs(chunk);
    return chunk;
}

// The distance between two chunks of a circuit, by the shorter way round. Name guessed.
// FUNCTION: SPEL 0x004773c0
int ChunkDistance(int a, int b)
{
    int distance = abs(a - b);
    if (distance > g_chunkCount / 2)
        return g_chunkCount - distance;
    return distance;
}

// FUNCTION: SPEL 0x004773f0
void SetAddedColor(float red, float green, float blue)
{
    g_addedRed = red;
    g_addedGreen = green;
    g_addedBlue = blue;
}

// SYNTHETIC: SPEL 0x00477410
// $CRT_CPP_Initializer
