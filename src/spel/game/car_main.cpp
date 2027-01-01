// The cars on the road. Original file: RED\Game\prog\Car_main.cpp. The functions from 0x00419c80 on
// lie between Car_main.cpp and Car_Parts.cpp, so for these the file is a guess.
// get_free_car_list_entry comes from its message, the other names are ours.
//
// FatalError gets the path and the line of the original source, so they are written out here.
#include <iostream>

// GLOBAL: SPEL 0x00518ad9
// _Ios_init

// GLOBAL: SPEL 0x00518ad8
// _Wios_init

#include "../dxdraw/initlib.h"
#include "../engine/animsys.h"
#include "../engine/ifc_main.h"
#include "../engine/obj_main.h"
#include "../engine/object.h"
#include "../engine/object3d.h"
#include "ai.h"
#include "car_data.h"
#include "car_main.h"
#include "car_parts.h"
#include "plr_car.h"
#include "settings.h"
#include "snd_main.h"
#include "vehicles.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\Car_main.cpp"

void InitAiRecords();   // 0x0040af90
void InitAllCops();     // 0x00414e50
void InitTraffic();     // 0x004166d0
void MakeOpponents();   // 0x0041cfc0
void init_player_car(); // 0x00439fa0

float GetWidth(int object);  // 0x004196d0
float GetLength(int object); // 0x00419710
void SetShadow(int object);  // 0x00419c80
void DeleteShadow();         // 0x00419ca0

// GLOBAL: SPEL 0x00518ae0
CarListEntry g_carList[CAR_LIST_COUNT] = {0};

// SYNTHETIC: SPEL 0x00419d30
// $CRT_CPP_Initializer

// FUNCTION: SPEL 0x00419860
float GetTopSpeed(int car)
{
    if (car < 0 || car >= CAR_COUNT)
        FatalError("%s (%d) Incorrect index car : %d", SOURCE, 370, car);
    float speed;
    if (g_gearboxLevel)
        speed = g_aiCarData[car].m_maxSpeed[1][5];
    else
        speed = g_aiCarData[car].m_maxSpeed[0][4];
    if (g_engineLevel)
        speed += 4.0f;
    return speed;
}

// FUNCTION: SPEL 0x004198c0
void InitGameCars()
{
    GetConnectedTypes()->ReadTypes();
    init_player_car();
    InitTraffic();
    MakeOpponents();
    InitAiRecords();
    InitAllCops();
}

// FUNCTION: SPEL 0x004198f0
void CloseGameCars()
{
    DeleteShadow();
}

// FUNCTION: SPEL 0x00419900
int MakeCar(std::string name, int chunk, int lane, int side, int direction, int (*handler)(int), int (*hit)(int),
            int kind)
{
    Vector3 angle(0.0f, 0.0f, 0.0f);
    Vector3 velocity(0.0f, 0.0f, 0.0f);
    Vehicle& vehicle = g_vehicles.Get(name);
    if (g_vehicles.Find(name) == -1)
        FatalError("%s (%d) Could not find vehicle %s", SOURCE, 462, name.c_str());
    chunk = WrapChunk(chunk);
    Vector3 position = GetLanePosition(chunk, lane, side);
    int sample = g_sndEngine.m_sources.Add(vehicle.m_sound.c_str());
    int type = g_animSystem.Find(vehicle.m_model.c_str());
    int object = CreateObjectFromList(position, angle, type, 0, handler, hit, 0, sample);
    float length = GetLength(object);
    float width = GetWidth(object);
    SetObjectBody(object, velocity, 0.0f, (float)vehicle.m_mass, 0.05f, length, width);
    AlignWithRoad(object, chunk, direction);
    g_objects[object].m_previousChunk = chunk;
    g_objects[object].m_chunk = chunk;
    g_objects[object].m_isOpposite = side;
    if (kind == CAR_PLAYER || kind == CAR_OPPONENT || kind == CAR_COP)
        g_objects[object].m_usesBothSides = 1;
    Object& car = g_objects[object];
    car.m_waypoint = GetLaneWaypoint(chunk, lane, side);
    if (kind == CAR_OPPONENT || kind == CAR_PLAYER)
        g_objects[object].m_handler = UpdateSuspension;
    else
        g_objects[object].m_handler = DropOnGround;
    AddToWaypoint(object, 0);
    SetShadow(object);
    AddToCarList(object, kind);
    AddMovingObject(object);
    g_objectTypes[g_objects[object].m_type].UpdateMatrix();
    return object;
}

// FUNCTION: SPEL 0x00419bd0
void MakeShadow()
{
    Vector3 angle(0.0f, 0.0f, 0.0f);
    Vector3 position(0.0f, 0.0f, 0.0f);
    int type = g_animSystem.Find("S_SHADOW");
    g_shadowType = CreateObjectType(position, angle, type, 0, 0);
    g_objectTypes[g_shadowType].m_matrixMode = 2;
}

// FUNCTION: SPEL 0x00419c80
void SetShadow(int object)
{
    g_objects[object].m_shadowType = g_shadowType;
}

// FUNCTION: SPEL 0x00419ca0
void DeleteShadow()
{
    DeleteObjectType(g_shadowType);
}

// FUNCTION: SPEL 0x00419cb0
int get_free_car_list_entry()
{
    for (int i = 0; i < CAR_LIST_COUNT; i++)
        if (!g_carList[i].m_isUsed)
            return i;
    FatalError("(get_free_car_list_entry) no more free entry's");
    return -1;
}

// FUNCTION: SPEL 0x00419ce0
void ClearCarList()
{
    for (int i = 0; i < CAR_LIST_COUNT; i++)
    {
        g_carList[i].m_isUsed = 0;
        g_carList[i].m_kind = 0;
        g_carList[i].m_object = 0;
    }
}

// FUNCTION: SPEL 0x00419d00
void AddToCarList(int object, int kind)
{
    int index = get_free_car_list_entry();
    g_carList[index].m_isUsed = 1;
    g_carList[index].m_object = object;
    g_carList[index].m_kind = kind;
}
