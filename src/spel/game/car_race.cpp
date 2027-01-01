// The other racers at the start of a race and at the finish. These functions lie between car_phys.cpp
// and car_snd.cpp, so the name of the file is a guess; the other names are ours.
#include <iostream>

// GLOBAL: SPEL 0x00519a1d
// _Ios_init

// GLOBAL: SPEL 0x00519a1c
// _Wios_init

#include "../davisupportlib/format.h"
#include "../dxdraw/initlib.h"
#include "../engine/ifc_main.h"
#include "../engine/object.h"
#include "../engine/waypoint.h"
#include "ai.h"
#include "ai_main.h"
#include "car_main.h"
#include "car_parts.h"
#include "car_race.h"
#include "car_trailer.h"
#include "car_whl.h"
#include "gm_clock.h"
#include "plr_car.h"
#include "plr_main.h"
#include "settings.h"
#include "vehicles.h"

// These two are functions, because MakeOpponents gets other code without them.
inline void SetObjectBits(int object, int bits)
{
    g_objects[object].m_flags |= bits;
}

inline void SetAlwaysHandled(int object, int value)
{
    g_objects[object].m_isAlwaysHandled = value;
}

// Nothing that was found calls it, and it does nothing with the chunks it works out.
// FUNCTION: SPEL 0x0041cf80
void WrapOpponentChunks()
{
    for (int i = 0; i < g_opponentCount; i++)
        WrapChunk(g_startChunk - g_racers[i].m_position);
}

// FUNCTION: SPEL 0x0041cfc0
void MakeOpponents()
{
    ConnectedTypes* connectedTypes = GetConnectedTypes();
    if (!g_hasOpponents)
    {
        Log("Opponents are disabled!\n");
        return;
    }
    int side;
    if (!g_direction)
        side = g_isBritish != 1;
    else
        side = g_isBritish == 1;
    PlaceOpponents();
    CreateOpponentTimers();
    int car = 0;
    for (int i = 0; i < g_opponentCount; i++)
    {
        int chunk = WrapChunk(g_startChunk - g_racers[i].m_position);
        int lane = g_racers[i].m_position & 1;
        if (car == g_playerCar)
            car++;
        std::string name = FormatString("RACER_%d", car);
        int type = g_vehicles.Get(name).m_type;
        int behavior;
        switch (type)
        {
        case 0:
            behavior = 7;
            break;
        case 1:
            behavior = 9;
            break;
        case 2:
            behavior = 8;
            break;
        case 5:
            behavior = 12;
            break;
        case 4:
            behavior = 11;
            break;
        case 6:
            behavior = 13;
            break;
        default:
            behavior = 10;
            break;
        }
        int object = MakeCar(name, chunk, lane, side, 1, HandleRacer, mesh_damage_collision_func, CAR_OPPONENT);
        AddAi(object, behavior, GetLaneWaypoint(chunk, lane, side), lane);
        g_objects[object].m_isOnTrack = 0;
        switch (car)
        {
        case 0:
            MakeTrailer(object, "Caravan");
            break;
        case 2:
            MakeTrailer(object, "Vouwwagen");
            break;
        case 4:
            MakeTrailer(object, "Jetski");
            break;
        }
        SetObjectBits(object, 3);
        connectedTypes->AddParts(object, name, HandlePart);
        InitWheels(type, object);
        SetAlwaysHandled(object, 1);
        g_aiRecords[i].m_object = object;
        g_aiRecords[i].m_car = car;
        g_racers[i].m_object = object;
        g_racers[i].m_isFinished = 0;
        g_racers[i].m_unk0x14 = 0;
        g_racers[i].m_car = car;
        Log("racer car added, object nr. = %d.\n", object);
        car++;
    }
}

// Gives the opponents the places that the player does not have.
// FUNCTION: SPEL 0x0041d330
void PlaceOpponents()
{
    int isTaken[OPPONENT_COUNT + 1] = {0, 0, 0, 0, 0, 0, 0};
    isTaken[g_playerPosition] = 1;
    for (int i = 0; i < g_opponentCount; i++)
    {
        for (int position = 0; position < g_opponentCount + 1; position++)
        {
            if (!isTaken[position])
            {
                g_racers[i].m_position = position;
                isTaken[position] = 1;
                break;
            }
        }
    }
}

// Works out when the opponents that are still driving would finish, and the places that follow from it.
// FUNCTION: SPEL 0x0041d3b0
void FinishOpponents()
{
    int i;
    for (i = 0; i < g_opponentCount; i++)
    {
        if (!g_racers[i].m_isFinished)
        {
            Log("Racer %d not yet finished\n", i);
            StopOpponentTimer(g_aiRecords[i].m_object);
            int count = g_lapCount * g_chunkCount;
            Log("Total travelled distance: %d\n", g_aiStates[g_objects[g_aiRecords[i].m_object].m_ai].m_chunksDriven);
            Log("Total chunks:%d Player:%d\n", count, g_playerChunksDriven);
            int left = g_playerChunksDriven - g_aiStates[g_objects[g_aiRecords[i].m_object].m_ai].m_chunksDriven;
            Log("Chunks to go:%d\n", left);
            int chunkTime = g_racers[i].m_time / (count - left);
            Log("Timer per chunk:%d\n", chunkTime);
            int extra = chunkTime * left;
            Log("Extra time to finish track:%d\n", extra);
            g_racers[i].m_time += extra;
            Log("Final time:%d\n", g_racers[i].m_time);
        }
    }
    for (i = 0; i < g_opponentCount; i++)
    {
        g_racers[i].m_position = 0;
        for (int j = 0; j < g_opponentCount; j++)
            if (j != i && g_racers[i].m_time > g_racers[j].m_time)
                g_racers[i].m_position++;
    }
    for (i = 0; i < g_opponentCount; i++)
        if (g_racers[i].m_position >= g_playerPosition)
            g_racers[i].m_position++;
}

// FUNCTION: SPEL 0x0041d530
void CreateOpponentTimers()
{
    if (g_hasOpponents)
    {
        CreateTimer(8, 0xfffffff, 0);
        CreateTimer(9, 0xfffffff, 0);
        CreateTimer(10, 0xfffffff, 0);
        CreateTimer(12, 0xfffffff, 0);
        CreateTimer(13, 0xfffffff, 0);
        CreateTimer(14, 0xfffffff, 0);
    }
}

// FUNCTION: SPEL 0x0041d5a0
void StartOpponentTimers()
{
    if (g_hasOpponents)
    {
        ResetTimer(8);
        ResetTimer(9);
        ResetTimer(10);
        ResetTimer(12);
        ResetTimer(13);
        ResetTimer(14);
    }
}

// At its finish.
// FUNCTION: SPEL 0x0041d5e0
void StopOpponentTimer(int object)
{
    if (!g_hasOpponents)
        return;
    if (g_racers[0].m_object == object)
    {
        g_racers[0].m_time = GetTimer(8);
        PauseTimer(8);
        g_racers[0].m_isFinished = 1;
    }
    if (g_racers[1].m_object == object)
    {
        g_racers[1].m_time = GetTimer(9);
        PauseTimer(9);
        g_racers[1].m_isFinished = 1;
    }
    if (g_racers[2].m_object == object)
    {
        g_racers[2].m_time = GetTimer(10);
        PauseTimer(10);
        g_racers[2].m_isFinished = 1;
    }
    if (g_racers[3].m_object == object)
    {
        g_racers[3].m_time = GetTimer(12);
        PauseTimer(12);
        g_racers[3].m_isFinished = 1;
    }
    if (g_racers[4].m_object == object)
    {
        g_racers[4].m_time = GetTimer(13);
        PauseTimer(13);
        g_racers[4].m_isFinished = 1;
    }
    if (g_racers[5].m_object == object)
    {
        g_racers[5].m_time = GetTimer(14);
        PauseTimer(14);
        g_racers[5].m_isFinished = 1;
    }
}

// FUNCTION: SPEL 0x0041d6e0
void PauseOpponentTimers()
{
    int timers[OPPONENT_COUNT] = {8, 9, 10, 12, 13, 14};
    if (g_hasOpponents)
        for (int i = 0; i < OPPONENT_COUNT; i++)
            PauseTimer(timers[i]);
}

// FUNCTION: SPEL 0x0041d740
void ResumeOpponentTimers()
{
    int timers[OPPONENT_COUNT] = {8, 9, 10, 12, 13, 14};
    if (g_hasOpponents)
        for (int i = 0; i < OPPONENT_COUNT; i++)
            ResumeTimer(timers[i]);
}

// SYNTHETIC: SPEL 0x0041d7a0
// $CRT_CPP_Initializer
