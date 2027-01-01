// The train that runs along a path of type 4. The original file is not known: it lies between
// pth_main.cpp and pth_trfc.cpp, so its name is a guess. The names are ours.
#include <math.h>

#include "../engine/animsys.h"
#include "../engine/math3d.h"
#include "../engine/obj_main.h"
#include "../engine/object.h"
#include "paths.h"
#include "plr_car.h"
#include "snd_main.h"

// FUNCTION: SPEL 0x0044e150
void InitTrainPath(int path)
{
    int list = g_animSystem.Find("C_TREIN");
    int object = CreateObjectFromList(Vector3(0.0f, 0.0f, 0.0f), Vector3(0.0f, 0.0f, 0.0f), list, 0, 0, 0, 0, 0);
    SetObjectSound(object, "TRAIN");
    g_objects[object].m_isOn = 0;
    g_paths[path].m_object = object;
}

// FUNCTION: SPEL 0x0044e220
void FreeTrainPath(int path)
{
    if (g_paths[path].m_object != -1)
        DeleteObject(g_paths[path].m_object);
}

// FUNCTION: SPEL 0x0044e240
int StartTrainPath(int path)
{
    PathState state;
    g_objects[g_paths[path].m_object].m_isOn = 1;
    state.m_isRunning = 1;
    state.m_tension = 0.5f;
    state.m_camera = -1;
    state.m_object = g_paths[path].m_object;
    state.m_path = path;
    state.m_isRepeated = 0;
    state.m_isClosed = 0;
    AddActivePath(&state);
    return 1;
}

// FUNCTION: SPEL 0x0044e2c0
void EndTrainPath(PathState* state)
{
    if (state->m_object != -1)
    {
        int sound = g_objects[state->m_object].m_sample;
        g_sndEngine.m_sources.Get(sound)->Stop();
        g_objects[state->m_object].m_isOn = 0;
    }
}

// Moves the object one step, with its front along the path.
// FUNCTION: SPEL 0x0044e310
int UpdateTrainPath(PathState* state)
{
    Vector3 position, next;
    int object = state->m_object;
    PlayObjectSound(object, 1);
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
        Vector3 direction = next - position;
        double angle = atan2(direction.z, direction.x);
        state->m_step++;
        g_objectTypes[g_objects[object].m_type].m_angle = (angle - PI * 0.5f) * g_sineScale / TWO_PI;
        g_objectTypes[g_objects[object].m_type].m_position = position;
        g_objectTypes[g_objects[object].m_type].UpdateMatrix();
    }
    if (g_paths[state->m_path].m_lastChunk != 0 && g_paths[state->m_path].m_lastChunk == g_playerChunk)
    {
        state->m_isRunning = 0;
        return 1;
    }
    return 0;
}

// SYNTHETIC: SPEL 0x0044e4a0
// $CRT_CPP_Initializer
