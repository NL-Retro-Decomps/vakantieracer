// The objects beside and on the road. Original file: RED\Game\prog\tob_main.cpp. The other tob_ files are
// about one type of object each. The names are ours.
//
// The number in a name is the type, the row of g_objectHandlers. It has two functions for a
// type: the handler, and one for a collision, which only returns 1.
#include <iostream>

// GLOBAL: SPEL 0x0054d33d
// _Ios_init

// GLOBAL: SPEL 0x0054d33c
// _Wios_init

#include "../dxdraw/initlib.h"
#include "../engine/animsys.h"
#include "../engine/ifc_main.h"
#include "../engine/math3d.h"
#include "../engine/mesh.h"
#include "../engine/obj_main.h"
#include "../engine/obj_mstx.h"
#include "../engine/obj_mstx_cache.h"
#include "../engine/object.h"
#include "anm_type.h"
#include "events.h"
#include "plr_car.h"
#include "snd_main.h"
#include "tob_main.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\tob_main.cpp"

void SetObjectSource(int object, int type);
void MakeBody0(int object, Vector3 velocity);
void MakeBody13000(int object, Vector3 velocity);
void MakeBody1300(int object, Vector3 velocity);
void MakeBody400(int object, Vector3 velocity);
void MakeBody300(int object, Vector3 velocity);
void MakeBody300Too(int object, Vector3 velocity);
void init_ot_animation(int object);
void init_ot_start_anim(int object);
void MakeCop(int object); // 0x00414e60
int HandleType1(int object);
int HandleType2(int object);
int HandleType3(int object);
int HandleTrafficLight(int object);
int HandleType6(int object);
int HandleSpeedCamera(int object);
int HandleType8(int object);
int HandleType10(int object);
int HandleAnimation(int object);
int HandleStartLights(int object);
int HandleType18(int object);
int CollideType18(int);
int HandleType19(int object);
int CollideType19(int);
int HandleType20(int object);
int CollideType20(int);
int HandleType21(int object);
int CollideType21(int);
int HandleType22(int object);
int CollideType22(int);
int HandleType23(int object);
int CollideType23(int);
int HandleType24(int object);
int CollideType24(int);
int HandleBonus(int object);
int CollideType25(int);
int HandleType26(int object);
int CollideType26(int);
int HandleType27(int object);
int CollideType27(int);
void InitTrafficLights();
void InitType6();
void InitType8();

const int OBJECT_TYPE_COUNT = 28;

struct ObjectHandler
{
    int m_type;
    int (*m_handler)(int object);
    int (*m_collisionHandler)(int object);
};

// GLOBAL: SPEL 0x004fe390
ObjectHandler g_objectHandlers[OBJECT_TYPE_COUNT] = {
    {0, 0, 0},
    {1, HandleType1, 0},
    {2, HandleType2, 0},
    {3, HandleType3, 0},
    {4, HandleTrafficLight, 0},
    {5, 0, 0},
    {6, HandleType6, 0},
    {7, HandleSpeedCamera, 0},
    {8, HandleType8, 0},
    {9, 0, 0},
    {10, HandleType10, 0},
    {11, 0, 0},
    {12, HandleAnimation, 0},
    {13, HandleStartLights, 0},
    {14, 0, 0},
    {15, HandleAnimation, 0},
    {16, 0, 0},
    {17, 0, 0},
    {18, HandleType18, CollideType18},
    {19, HandleType19, CollideType19},
    {20, HandleType20, CollideType20},
    {21, HandleType21, CollideType21},
    {22, HandleType22, CollideType22},
    {23, HandleType23, CollideType23},
    {24, HandleType24, CollideType24},
    {25, HandleBonus, CollideType25},
    {26, HandleType26, CollideType26},
    {27, HandleType27, CollideType27},
};

// FUNCTION: SPEL 0x0043ef80
void InitObjectHandlers()
{
    for (int i = 0; i < OBJECT_TYPE_COUNT; i++)
        SetStaticHandler(g_objectHandlers[i].m_type, g_objectHandlers[i].m_handler,
                         g_objectHandlers[i].m_collisionHandler);
    InitType6();
    InitType8();
    InitTrafficLights();
}

// Whether the player's car, or what hangs behind it, touches the object.
// FUNCTION: SPEL 0x0043efc0
int TouchesPlayer(int object, int* other)
{
    if (DoObjectsTouch(object, g_playerObject))
    {
        *other = g_playerObject;
        return 1;
    }
    if (g_objects[g_playerObject].m_trailer != -1 && DoObjectsTouch(object, g_objects[g_playerObject].m_trailer))
    {
        *other = g_objects[g_playerObject].m_trailer;
        return 1;
    }
    return 0;
}

// FUNCTION: SPEL 0x0043f040
int IsNear(int object, int other, float distance)
{
    g_objects[object].GetMesh();
    int mesh = g_objects[other].GetMesh();
    Vector3& otherPosition = g_objectTypes[g_objects[other].m_type].m_position;
    Vector3& position = g_objectTypes[g_objects[object].m_type].m_position;
    float x = position.x - otherPosition.x;
    float z = position.z - otherPosition.z;
    float reach = g_meshes[mesh].m_bounds.m_radius;
    reach += distance;
    if (x * x + z * z < reach * reach)
        return 1;
    return 0;
}

// FUNCTION: SPEL 0x0043f100
int HandleType1(int object)
{
    Log("Handle object %d with type play sample\n", object);
    PlayObjectSound(object, 1);
    return 1;
}

// FUNCTION: SPEL 0x0043f130
int HandleType10(int object)
{
    g_objects[object].GetVelocity() *= 0.9f;
    g_objects[object].m_turnSpeed *= 0.9f;
    return 1;
}

// FUNCTION: SPEL 0x0043f1a0
int HandleAnimation(int object)
{
    g_animTypes.Update(object);
    return 1;
}

// FUNCTION: SPEL 0x0043f1c0
int HandleStartLights(int object)
{
    if (g_startLights == 1 && g_animTypes.Update(object))
        g_startLights = 0;
    return 1;
}

// From degrees to steps of the table of sines.
inline float ToTableAngle(float degrees)
{
    return degrees * (g_sineScale * (1.0f / 360.0f));
}

// That these two were functions is a guess: PlaceObject only matches with them.
inline void SetName(int object, const std::string& name)
{
    g_objects[object].SetName(name);
}

inline void SetState(int object, int state)
{
    g_objects[object].m_state = state;
}

// Makes an object of a stage with the handlers and the body of its type. Objects with a texture of their own share
// it through the cache, when they have one of four types. GetAnim changes the extension of path into INI.
// FUNCTION: SPEL 0x0043f1f0
void PlaceObject(int type, const char* name, char* path, Vector3 angle, Vector3 position, int sample, int chunk,
                 int hasOwnTexture)
{
    int texture;
    int mesh;
    Vector3 velocity(0.0f, 0.0f, 0.0f);

    bool isLoaded = g_animSystem.IsLoaded(name);
    if (hasOwnTexture)
    {
        switch (type)
        {
        case 11:
        case 14:
            Log("%s[%d] : Cached object CACHE_PIPELINE_1 found\n", SOURCE, 287);
            if (!g_textureCache.IsFilled(0))
            {
                Log("%s[%d] : First time, filling the cache CACHE_PIPELINE_1 \n", SOURCE, 289);
                GetAnim(name, path, &mesh, &texture, hasOwnTexture, 1);
                g_textureCache.Fill(0, texture);
                Log("Texture cache CACHE_PIPELINE_1 filled\n");
            }
            else
            {
                Log("%s[%d] : Cache CACHE_PIPELINE_1 allready filled, loading only to sysmem\n", SOURCE, 294);
                GetAnim(name, path, &mesh, &texture, hasOwnTexture, 0);
                g_textureCache.Add(0, texture);
                Log("Added texture to cache CACHE_PIPELINE_1 \n");
            }
            break;
        case 16:
        case 17:
            Log("%s[%d] : Cached object CACHE_PIPELINE_2 found\n", SOURCE, 304);
            if (!g_textureCache.IsFilled(1))
            {
                Log("%s[%d] : First time, filling the cache CACHE_PIPELINE_2 \n", SOURCE, 306);
                GetAnim(name, path, &mesh, &texture, hasOwnTexture, 1);
                g_textureCache.Fill(1, texture);
                Log("Texture cache CACHE_PIPELINE_2 filled\n");
            }
            else
            {
                Log("%s[%d] : Cache CACHE_PIPELINE_2 allready filled, loading only to sysmem\n", SOURCE, 311);
                GetAnim(name, path, &mesh, &texture, hasOwnTexture, 0);
                g_textureCache.Add(1, texture);
                Log("Added texture to cache CACHE_PIPELINE_2 \n");
            }
            break;
        default:
            if (!isLoaded)
                GetAnim(name, path, &mesh, &texture, hasOwnTexture, 1);
            break;
        }
    }
    else if (!isLoaded)
        GetAnim(name, path, &mesh, &texture, 0, 1);
    if (!isLoaded && (mesh < 0 || texture < 0))
        FatalError("(%s):%d. Anim %s not found in etappe?.ini file", SOURCE, 342, name);

    angle.x = ToTableAngle(angle.x);
    angle.y = -ToTableAngle(angle.y);
    angle.z = ToTableAngle(angle.z);
    int (*handler)(int) = GetStaticHandler(type);
    int (*hit)(int) = GetStaticCollisionHandler(type);
    int object;
    Log("Creating object ");
    if (isLoaded)
    {
        Log("based on 3D anim\n");
        int list = g_animSystem.Find(name);
        object = CreateObjectFromList(position, angle, list, 0, handler, hit, 0, sample);
    }
    else
    {
        Log("based on mesh/texture\n");
        object = CreateObject(position, angle, mesh, texture, handler, hit, 0, sample);
    }
    g_objects[object].m_chunk = chunk;
    Log("Object created succesfully\n");

    switch (type)
    {
    case 2:
        SetObjectSound(object, "PION_HIT_CAR");
        break;
    case 7:
        SetObjectSound(object, "PAAL_HIT_CAR");
        break;
    case 3:
        SetObjectSound(object, "PAAL_HIT_CAR");
        break;
    case 1:
        SetObjectSource(object, sample);
        break;
    case 5:
    case 14:
    case 17:
        MakeBody0(object, velocity);
        break;
    case 8:
        MakeBody13000(object, velocity);
        break;
    case 9:
        MakeCop(object);
        break;
    case 10:
        MakeBody1300(object, velocity);
        break;
    case 12:
        init_ot_animation(object);
        break;
    case 13:
        Log("Loading start anim= [%s]\n", name);
        init_ot_start_anim(object);
        break;
    case 15:
        MakeBody0(object, velocity);
        init_ot_animation(object);
        break;
    case 18:
        SetObjectSound(object, "PAAL_HIT_GROUND");
        SetName(object, name);
        break;
    case 22:
        SetObjectSound(object, "PION_HIT_CAR");
        SetState(object, 0);
        break;
    case 21:
        MakeBody400(object, velocity);
        break;
    case 20:
        MakeBody300(object, velocity);
        break;
    case 19:
        MakeBody300Too(object, velocity);
        break;
    case 25:
        InitBonus(object, name);
        break;
    }
}

// FUNCTION: SPEL 0x0043f970
void SetObjectSource(int object, int type)
{
    Log("Adding object %d with type play sample!\n", type);
    if (type != -1)
    {
        int sample = g_sndEngine.m_sources.Add(type);
        g_objects[object].m_sample = sample;
        g_objects[object].m_isAlwaysHandled = 1;
    }
}

// FUNCTION: SPEL 0x0043f9c0
void MakeBody0(int object, Vector3 velocity)
{
    SetObjectBody(object, velocity, 0.0f, 0.0f, 0.1f, 4.0f, 1.0f);
    AddMovingObject(object);
}

// FUNCTION: SPEL 0x0043fa10
void MakeBody13000(int object, Vector3 velocity)
{
    SetObjectBody(object, velocity, 0.0f, 13000.0f, 0.2f, 4.0f, 1.0f);
    AddMovingObject(object);
}

// FUNCTION: SPEL 0x0043fa60
void MakeBody1300(int object, Vector3 velocity)
{
    SetObjectBody(object, velocity, 0.0f, 1300.0f, 0.2f, 4.0f, 1.0f);
    AddMovingObject(object);
}

// FUNCTION: SPEL 0x0043fab0
void MakeBody400(int object, Vector3 velocity)
{
    SetObjectBody(object, velocity, 0.0f, 400.0f, 0.2f, 4.0f, 1.0f);
    AddMovingObject(object);
}

// Nothing calls this one.
// FUNCTION: SPEL 0x0043fb00
void MakeBody100(int object, Vector3 velocity)
{
    SetObjectBody(object, velocity, 0.0f, 100.0f, 0.2f, 4.0f, 1.0f);
    AddMovingObject(object);
}

// FUNCTION: SPEL 0x0043fb50
void MakeBody300(int object, Vector3 velocity)
{
    SetObjectBody(object, velocity, 0.0f, 300.0f, 0.2f, 4.0f, 1.0f);
    AddMovingObject(object);
}

// FUNCTION: SPEL 0x0043fba0
void MakeBody300Too(int object, Vector3 velocity)
{
    SetObjectBody(object, velocity, 0.0f, 300.0f, 0.2f, 4.0f, 1.0f);
    AddMovingObject(object);
}

// FUNCTION: SPEL 0x0043fbf0
void init_ot_animation(int object)
{
    Log("init_ot_animation\n");
    g_animTypes.AddObject(object);
    g_objects[object].m_isAlwaysHandled = 1;
}

// FUNCTION: SPEL 0x0043fc30
void init_ot_start_anim(int object)
{
    Log("init_ot_start_anim\n");
    g_animTypes.AddObject(object);
    g_objects[object].m_isAlwaysHandled = 1;
    g_startLights = 0;
}

// SYNTHETIC: SPEL 0x0043fc70
// $CRT_CPP_Initializer
