// The cars of the traffic that follow a path of type 6, and the ones of type 9 and 10 that wait at
// a path and then join the traffic. Original file: RED\Game\prog\pth_trfc.cpp. The last two functions
// lie between it and anm_check.cpp, so for these the file is a guess. The names are ours.
//
// FatalError gets the path and the line of the original source, so they are written out here.
#include <iostream>

// GLOBAL: SPEL 0x00563441
// _Ios_init

// GLOBAL: SPEL 0x00563440
// _Wios_init

#include <math.h>
#include <stdlib.h>

#include "../dxdraw/initlib.h"
#include "../engine/animsys.h"
#include "../engine/d3dutils.h"
#include "../engine/ifc_main.h"
#include "../engine/obj_main.h"
#include "../engine/object.h"
#include "../engine/rd_main.h"
#include "../engine/timing.h"
#include "ai.h"
#include "ai_traf.h"
#include "car_whl.h"
#include "paths.h"
#include "plr_car.h"
#include "snd_main.h"
#include "vehicles.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\pth_trfc.cpp"

// The code only matches when these are functions that the compiler copies into the callers.
inline void SetHighSound(int object)
{
    SetObjectSound(object, "HOOG4");
}

inline void StopObject(int object)
{
    g_objects[object].m_unk0x58 = 0;
}

inline void SetObjectBits(int object, int bits)
{
    g_objects[object].m_unk0x18 = bits;
}

inline Object& GetObject(int object)
{
    return g_objects[object];
}

inline D3DMATRIX& GetMatrix(int type)
{
    return g_objectTypes[type].m_matrix;
}

// This one has to be apart from the next.
inline Vector3 GetNormalized(const Vector3& vector)
{
    float length = (float)sqrt(vector.x * vector.x + vector.y * vector.y + vector.z * vector.z);
    return vector / length;
}

inline void Normalize(Vector3* vector)
{
    *vector = GetNormalized(*vector);
}

// FUNCTION: SPEL 0x0044e550
void InitTrafficPath(int path)
{
    std::string name;
    if (g_trafficTypeCount == 0)
        FatalError("%s (%d) No traffic types available", SOURCE, 68);
    name = g_trafficTypes[rand() % g_trafficTypeCount].m_name;
    Vehicle& vehicle = g_vehicles.Get(name);
    int list = g_animSystem.Find(vehicle.m_model.c_str());
    int object = CreateObjectFromList(Vector3(0.0f, 0.0f, 0.0f), Vector3(0.0f, 0.0f, 0.0f), list, 0, 0, 0, 0, 0);
    SetHighSound(object);
    StopObject(object);
    SetObjectBits(object, 2);
    AddCarLights(vehicle.GetType(), object);
    g_paths[path].m_object = object;
}

// FUNCTION: SPEL 0x0044e730
void FreeTrafficPath(int path)
{
    if (g_paths[path].m_object != -1)
        DeleteObject(g_paths[path].m_object);
}

// FUNCTION: SPEL 0x0044e750
int StartTrafficPath(int path)
{
    PathState state;
    g_objects[g_paths[path].m_object].m_unk0x58 = 1;
    state.m_isRunning = 1;
    state.m_tension = 0.5f;
    state.m_camera = -1;
    state.m_object = g_paths[path].m_object;
    state.m_path = path;
    state.m_isRepeated = 1;
    state.m_isClosed = 0;
    AddActivePath(&state);
    return 1;
}

// FUNCTION: SPEL 0x0044e7d0
void EndTrafficPath(PathState* state)
{
    if (state->m_object != -1)
    {
        int sound = g_objects[state->m_object].m_sample;
        g_sndEngine.m_sources.Get(sound)->Stop();
        g_objects[state->m_object].m_unk0x58 = 0;
    }
}

// Moves the car one step, with its front along the path. At the end another car starts, with another
// time.
// FUNCTION: SPEL 0x0044e820
int UpdateTrafficPath(PathState* state)
{
    Vector3 position, next, direction, side, up;
    if (g_trafficTypeCount == 0)
        FatalError("%s (%d) No traffic types available", SOURCE, 186);
    int object = state->m_object;
    PlayObjectSound(object, 1);
    if (state->m_step < state->m_stepCount - 2)
    {
        position =
            GetPathPosition(state->m_path, state->m_stepCount, state->m_step, state->m_tension, state->m_isClosed);
        next = GetPathPosition(state->m_path, state->m_stepCount, state->m_step + 1, state->m_tension,
                               state->m_isClosed);
    }
    state->m_step++;
    if (state->m_step >= state->m_stepCount - 2)
    {
        if (state->m_isRepeated)
        {
            std::string name = g_trafficTypes[rand() % g_trafficTypeCount].m_name;
            Vehicle& vehicle = g_vehicles.Get(name);
            int list = g_animSystem.Find(vehicle.m_model.c_str());
            g_objectTypes[g_objects[state->m_object].m_type].m_list = list;
            float time = rand() % 5 + 5.0f;
            state->m_stepCount = (int)(time / g_timing.GetElapsed());
            RoundSteps(state);
            state->m_step = 0;
        }
    }
    else
    {
        int type = g_objects[object].m_type;
        direction = next - position;
        Normalize(&direction);
        side.x = direction.z;
        side.y = 0.0f;
        side.z = -direction.x;
        up = CrossProduct(direction, side);
        SetAxisX(g_objectTypes[type].m_matrix, side);
        SetAxisY(g_objectTypes[type].m_matrix, up);
        SetAxisZ(g_objectTypes[type].m_matrix, direction);
        GetMatrix(type)(3, 0) = position.x;
        GetMatrix(type)(3, 1) = position.y;
        GetMatrix(type)(3, 2) = position.z;
        GetObject(object).m_chunk = g_road.FindChunk(g_playerChunk, position);
    }
    if (g_paths[state->m_path].m_lastChunk != 0 && g_paths[state->m_path].m_lastChunk == g_playerChunk)
    {
        state->m_isRunning = 0;
        return 1;
    }
    return 0;
}

// FUNCTION: SPEL 0x0044ec30
void InitJoinPath(int path)
{
    std::string name;
    if (g_trafficTypeCount == 0)
        FatalError("%s (%d) No traffic types available", SOURCE, 291);
    name = g_trafficTypes[rand() % g_trafficTypeCount].m_name;
    Vehicle& vehicle = g_vehicles.Get(name);
    int list = g_animSystem.Find(vehicle.m_model.c_str());
    int object = CreateObjectFromList(Vector3(0.0f, 0.0f, 0.0f), Vector3(0.0f, 0.0f, 0.0f), list, 0,
                                      HandleTrafficCar, mesh_damage_collision_func, 0, 0);
    SetObjectBody(object, Vector3(0.0f, 0.0f, 0.0f), 0.0f, 1300.0f, 0.2f, 4.0f, 1.0f);
    AddMovingObject(object);
    SetObjectSound(object, "HOOG4");
    g_objects[object].m_unk0x5c = 1;
    StopObject(object);
    SetObjectBits(object, 3);
    AddCarLights(vehicle.GetType(), object);
    g_paths[path].m_object = object;
}

// FUNCTION: SPEL 0x0044ee80
void FreeJoinPath(int path)
{
    if (g_paths[path].m_object != -1)
        DeleteObject(g_paths[path].m_object);
}

// The car stands at the first point until its record in the traffic lets it drive.
// FUNCTION: SPEL 0x0044eea0
int StartJoinPath(int path)
{
    int object = g_paths[path].m_object;
    Vector3 position;
    position.x = g_paths[FindPath(path)].m_points[0].m_x;
    position.y = g_paths[FindPath(path)].m_points[0].m_y;
    position.z = g_paths[FindPath(path)].m_points[0].m_z;
    g_objectTypes[g_objects[object].m_type].m_position = position;
    g_objects[object].m_unk0x58 = 1;
    g_objects[object].m_handler = DropOnGround;
    GetObject(object).m_chunk = g_road.FindChunk(g_playerChunk, position);
    AddTraffic(object, 2, 4, -1, path);
    return 1;
}

// FUNCTION: SPEL 0x0044efb0
int StartOppositeJoinPath(int path)
{
    int object = g_paths[path].m_object;
    Vector3 position;
    position.x = g_paths[FindPath(path)].m_points[0].m_x;
    position.y = g_paths[FindPath(path)].m_points[0].m_y;
    position.z = g_paths[FindPath(path)].m_points[0].m_z;
    g_objectTypes[g_objects[object].m_type].m_position = position;
    g_objects[object].m_unk0x58 = 1;
    g_objects[object].m_handler = DropOnGround;
    g_objects[object].m_isOpposite = -1;
    GetObject(object).m_chunk = g_road.FindChunk(g_playerChunk, position);
    AddTraffic(object, 3, 5, -1, path);
    return 1;
}

// SYNTHETIC: SPEL 0x0044f0d0
// $CRT_CPP_Initializer
