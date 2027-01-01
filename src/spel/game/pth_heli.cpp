// The helicopter that flies along a path of type 5. Original file: RED\Game\prog\pth_heli.cpp. The
// last two functions lie between it and pth_main.cpp, so for these the file is a guess. The names
// are ours.
//
// FatalError gets the path and the line of the original source, so they are written out here.
#include "../dxdraw/initlib.h"
#include "../engine/animsys.h"
#include "../engine/d3dutils.h"
#include "../engine/obj_main.h"
#include "../engine/object.h"
#include "paths.h"
#include "plr_car.h"
#include "snd_main.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\pth_heli.cpp"

// FUNCTION: SPEL 0x0044c780
void InitHelicopterPath(int path)
{
    Vector3 mainBlade(0.0f, 0.0f, 0.0f);
    Vector3 tailBlade(0.026f, 7.06f, -77.584f);
    int list = g_animSystem.Find("C_HELI");
    int object = CreateObjectFromList(Vector3(0.0f, 0.0f, 0.0f), Vector3(0.0f, 0.0f, 0.0f), list, 0, 0, 0, 0, 0);
    AddSubObject(object, g_animSystem.Find("C_LBLADE"), 0, mainBlade, Vector3(0.0f, 0.0f, 0.0f));
    AddSubObject(object, g_animSystem.Find("C_SBLADE"), 0, tailBlade, Vector3(0.0f, 0.0f, 0.0f));
    g_objects[object].m_isOn = 0;
    SetObjectSound(object, "HELI");
    if (path < 0 || path >= g_pathCount)
        FatalError("%s (%d) Path does not exist! \nPath: %d, paths available: %d", SOURCE, 70, path, g_pathCount);
    g_paths[path].m_object = object;
}

// FUNCTION: SPEL 0x0044c960
void FreeHelicopterPath(int path)
{
    if (path < 0 || path >= g_pathCount)
        FatalError("%s (%d) Path does not exist! \nPath: %d, paths available: %d", SOURCE, 94, path, g_pathCount);
    if (g_paths[path].m_object != -1)
    {
        FreeSubObjects(g_paths[path].m_object);
        DeleteObject(g_paths[path].m_object);
    }
}

// FUNCTION: SPEL 0x0044c9c0
int StartHelicopterPath(int path)
{
    PathState state;
    g_objects[g_paths[path].m_object].m_isOn = 1;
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

// FUNCTION: SPEL 0x0044ca40
void EndHelicopterPath(PathState* state)
{
    if (state->m_object != -1)
    {
        int sound = g_objects[state->m_object].m_sample;
        g_sndEngine.m_sources.Get(sound)->Stop();
        g_objects[state->m_object].m_isOn = 0;
    }
}

// Moves the helicopter one step, with its front along the path, and turns the blades.
// FUNCTION: SPEL 0x0044ca90
int UpdateHelicopterPath(PathState* state)
{
    Vector3 position, next, direction, side, up;
    int object = state->m_object;
    if (state->m_step < state->m_stepCount - 2)
    {
        position =
            GetPathPosition(state->m_path, state->m_stepCount, state->m_step, state->m_tension, state->m_isClosed);
        next = GetPathPosition(state->m_path, state->m_stepCount, state->m_step + 1, state->m_tension,
                               state->m_isClosed);
    }
    g_objects[object].m_chunk = g_playerChunk;
    if (state->m_step < state->m_stepCount - 2)
    {
        int type = g_objects[object].m_type;
        direction = next - position;
        direction = Normalize(direction);
        side.x = direction.z;
        side.y = 0.0f;
        side.z = -direction.x;
        side = Normalize(side);
        up = CrossProduct(direction, side);
        SetAxisX(g_objectTypes[type].m_matrix, side);
        SetAxisY(g_objectTypes[type].m_matrix, up);
        SetAxisZ(g_objectTypes[type].m_matrix, direction);
        g_objectTypes[type].m_matrix(3, 0) = position.x;
        g_objectTypes[type].m_matrix(3, 1) = position.y;
        g_objectTypes[type].m_matrix(3, 2) = position.z;
        g_objectTypes[g_objects[object].m_type].m_position = position;
        state->m_step++;
        g_objectTypes[g_objects[object].GetSubObject(0)].m_angle += 512.0f;
        g_objectTypes[g_objects[object].GetSubObject(1)].m_pitch += 512.0f;
    }
    PlayObjectSound(object, 1);
    if (g_paths[state->m_path].m_lastChunk != 0 && g_paths[state->m_path].m_lastChunk == g_playerChunk)
    {
        state->m_isRunning = 0;
        return 1;
    }
    return 0;
}

// SYNTHETIC: SPEL 0x0044cdf0
// $CRT_CPP_Initializer
