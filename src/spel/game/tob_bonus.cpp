// The bonuses, objects of type 25, and what they do for some time. The file has no known name, so this one
// is ours, like the other names.
//
// D3DVAL is the cast to float of Direct3D. The values are floats already, but without it, or without some
// brackets that look like too many, the compiler puts the instructions in another order.
#include "../dxdraw/font.h"
#include "../engine/camera.h"
#include "../engine/d3dev.h"
#include "../engine/d3dutils.h"
#include "../engine/math3d.h"
#include "../engine/mesh.h"
#include "../engine/mesh_list.h"
#include "../engine/object.h"
#include "../engine/timing.h"
#include "ai.h"
#include "car_data.h"
#include "cm_main.h"
#include "gm_clock.h"
#include "plr_car.h"
#include "script.h"
#include "settings.h"
#include "tob_main.h"

// GLOBAL: SPEL 0x0054d334
bool g_isBonusInvulnerable = false;

// A script gives the field of view that the camera has to go to, and how slowly it goes there.
// GLOBAL: SPEL 0x004fe2a4
float g_wantedFieldOfView = 0.45f;

// GLOBAL: SPEL 0x004fe2a8
float g_fieldOfViewDelay = 1.0f;

// The operator [] of the array is needed for the match, here and where the time is set.
inline float GetTimeSincePickup(int object)
{
    return g_timing.GetTime() - g_objectArray[object].m_pickupTime;
}

// The name is that of the bonus in the script. Here the operator is needed as well.
// FUNCTION: SPEL 0x0043d120
int InitBonus(int object, const char* name)
{
    g_objectArray[object].SetName(name);
    g_objectArray[object].m_pickupTime = g_timing.GetTime();
    g_objectArray[object].m_respawnTime = -1.0f;
    g_objectArray[object].m_fadeOutTime = 1.0f;
    g_objectArray[object].m_hasEffect = 0.0f;
    g_objectArray[object].m_state = 0;
    g_bonusScript.CallInit(object, g_objectArray[object].GetName());
    return 1;
}

// FUNCTION: SPEL 0x0043d260
void TurnBonus(int object)
{
    g_objectTypes[g_objects[object].m_type].Turn(g_objects[object].GetTurnSpeed());
}

// A bonus. State 0 waits for the player, 1 is the moment that it is taken, 2 fades out, 3 is gone
// until it comes back. The effect can last longer than the fading.
// FUNCTION: SPEL 0x0043d2c0
int HandleBonus(int object)
{
    int other = g_playerObject;
    switch (g_objects[object].m_state)
    {
    case 0:
        if (TouchesPlayer(object, &other))
            g_objects[object].m_state = 1;
        else
        {
            TurnBonus(object);
            g_bonusScript.CallFrame(object, g_objects[object].GetName());
        }
        break;
    case 1:
        g_bonusScript.CallPickup(object, g_objects[object].GetName());
        g_objectArray[object].m_pickupTime = g_timing.GetTime();
        g_objects[object].m_hasEffect = 1.0f;
        g_objects[object].m_state = 2;
        break;
    case 2:
        if (GetTimeSincePickup(object) >= D3DVAL(g_objects[object].m_fadeOutTime))
        {
            g_objects[object].m_unk0x50 = 0;
            g_objects[object].m_state = 3;
        }
        else
            g_bonusScript.CallFadeOut(object, g_objects[object].GetName());
        break;
    case 3:
        if (g_objects[object].m_respawnTime >= 0.0f
            && GetTimeSincePickup(object) >= D3DVAL(g_objects[object].m_respawnTime))
        {
            g_objects[object].m_unk0x50 = 1;
            g_objects[object].m_state = 0;
        }
        break;
    }
    if (D3DVAL(g_objects[object].m_hasEffect) != 0.0f
        && GetTimeSincePickup(object) >= D3DVAL(g_objects[object].m_effectDuration))
    {
        g_bonusScript.CallTurnOff(object, g_objects[object].GetName());
        g_objects[object].m_hasEffect = 0.0f;
    }
    g_objectTypes[g_objects[object].m_type].UpdateMatrix();
    return 1;
}

// FUNCTION: SPEL 0x0043d4e0
int CollideType25(int)
{
    return 1;
}

inline void ExtendTimer(int index, float seconds)
{
    float limit = g_timers[CheckTimerIndex(index)].m_limit + seconds * 1000.0f;
    if (limit <= 0.0f)
        limit = 0.0f;
    CreateTimer(index, (int)limit, 1);
    ResetTimer(index);
}

// FUNCTION: SPEL 0x0043d4f0
void MakeInvulnerable(float seconds)
{
    g_isBonusInvulnerable = true;
    ExtendTimer(15, seconds);
}

// FUNCTION: SPEL 0x0043d550
void UpdateInvulnerable()
{
    if (g_isBonusInvulnerable == true && IsTimerExpired(15))
    {
        g_isBonusInvulnerable = false;
        SetTimerLimit(15, 0);
    }
}

// FUNCTION: SPEL 0x0043d580
void FreezeRacers(float seconds)
{
    SetFreezeWanted(true);
    ExtendTimer(16, seconds);
}

// FUNCTION: SPEL 0x0043d5e0
void UpdateFreezeRacers()
{
    if (AreRacersFrozen() && IsTimerExpired(16))
    {
        SetFreezeWanted(false);
        SetTimerLimit(16, 0);
    }
}

// FUNCTION: SPEL 0x0043d610
void FastForward(float seconds, float force)
{
    SetExtraForce(force);
    ExtendTimer(17, seconds);
}

// FUNCTION: SPEL 0x0043d670
void UpdateFastForward()
{
    if (HasExtraForce() && IsTimerExpired(17))
    {
        ClearExtraForce();
        SetTimerLimit(17, 0);
    }
}

// Ends the effects of the bonuses, and lets the field of view go to the one that is wanted.
// FUNCTION: SPEL 0x0043d6a0
void UpdateBonusEffects()
{
    UpdateInvulnerable();
    UpdateFreezeRacers();
    UpdateFastForward();
    if (g_wantedFieldOfView != g_unk0x0054cc62)
    {
        g_unk0x0054cc62 += g_timing.GetElapsed() * (g_wantedFieldOfView - g_unk0x0054cc62) / g_fieldOfViewDelay;
        g_d3dDevice.SetProjection(GetProjectionMatrix(0.5f / g_unk0x0054cc62, 12500.0f, PI * g_unk0x0054cc62));
    }
}

// Like Object::GetMesh, but this one has to be inlined for the match.
inline int GetTypeMesh(ObjectType& type)
{
    switch (type.m_kind)
    {
    case 1:
        return type.m_mesh;
    case 2:
        return g_meshItems[g_meshLists[type.m_list].m_items[type.m_index]].m_mesh;
    }
    return type.m_mesh;
}

// The root of a square, but 1 for 0, so that one can divide by it.
inline float LengthOrOne(float square)
{
    if (square == 0.0f)
        return 1.0f;
    return sqrtf(square);
}

// Makes an object twice as large and lays the texture of its mesh so that it seems to mirror what is
// around it. Each corner gets the place in the picture for the direction in which the camera sees
// it mirrored. The numbers of the first corner are shown on the screen. Nothing that was found calls this.
// FUNCTION: SPEL 0x0043d790
void MapEnvironment(int object)
{
    int mesh = GetTypeMesh(g_objectTypes[g_objects[object].m_type]);
    g_objectTypes[g_objects[object].m_type].m_scale = Vector3(2.0f, 2.0f, 2.0f);
    D3DMATRIX matrix = g_objectTypes[g_objects[object].m_type].m_matrix;
    Vector3 position = g_objectTypes[g_objects[object].m_type].m_position;
    Vector3 camera = g_cameras[g_raceCameras.m_numbers[g_cameraKind]].m_position;
    for (int i = 0; i < g_meshes[mesh].m_vertexCount; i++)
    {
        Vector3 vertex(g_meshes[mesh].m_vertices[i].x, g_meshes[mesh].m_vertices[i].y,
                       g_meshes[mesh].m_vertices[i].z);
        vertex = RotateVector(vertex, matrix);
        if (i == 0)
            PrintText(0, 0, 240, "vertex x:%06f, y:%06f, z:%06f", vertex.x, vertex.y, vertex.z);
        Vector3 normal = GetAxisZ(matrix);
        vertex += position;
        if (i == 0)
            PrintText(0, 0, 260, "vertex x:%06f, y:%06f, z:%06f", vertex.x, vertex.y, vertex.z);
        Vector3 ray = vertex - camera;
        float length = sqrtf(ray.x * ray.x + ray.y * ray.y + ray.z * ray.z);
        Vector3 eye = ray / length;
        if (i == 0)
            PrintText(0, 0, 280, "eye x:%06f, y:%06f, z:%06f", eye.x, eye.y, eye.z);
        Vector3 reflection = normal * (2.0f * DotProduct(normal, eye)) - eye;
        Vector3 middle = reflection;
        if (i == 0)
            PrintText(0, 0, 300, "reflect x:%06f, y:%06f, z:%06f", reflection.x, reflection.y, reflection.z);
        middle.z += 1.0f;
        float size = 2.0f * LengthOrOne((middle.x * middle.x) + middle.y * middle.y + middle.z * middle.z);
        g_meshes[mesh].m_vertices[i].tu = middle.x / size + 0.5;
        g_meshes[mesh].m_vertices[i].tv = middle.y / size + 0.5;
    }
}

// SYNTHETIC: SPEL 0x0043dbb0
// $CRT_CPP_Initializer
