// How the cars of the opponents and the police drive. Original file: RED\Game\prog\ai_carc.cpp. The
// functions before 0x004018c0 come after its start-up functions, so they belong to it too.
// CalculateStearing and IsRacerBraking are named by the messages, the other names are ours.
//
// FatalError gets the path and the line of the original source, so they are written out here.
#include <iostream>

// GLOBAL: SPEL 0x005129c1
// _Ios_init

// GLOBAL: SPEL 0x005129c0
// _Wios_init

#include <float.h>
#include <stdlib.h>

#include "../dxdraw/initlib.h"
#include "../engine/ifc_main.h"
#include "../engine/object.h"
#include "../engine/timing.h"
#include "../engine/waypoint.h"
#include "ai.h"
#include "ai_main.h"
#include "ai_path.h"
#include "car_data.h"
#include "plr_car.h"
#include "plr_main.h"
#include "settings.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\ai_carc.cpp"

// How much an opponent slows down when it leads, and speeds up when it is behind.
struct LeadRule
{
    float m_ahead;  // up to this lead in chunks it has a fixed factor
    float m_behind; // and from this one
    float m_change; // of the factor, for each 50 chunks outside them
};

const int LEAD_RACER_COUNT = 3;

// For each difficulty and each value of dif_mod.
// GLOBAL: SPEL 0x004f0730
LeadRule g_leadRules[2][10][LEAD_RACER_COUNT] = {
    {
        {{25.0f, -25.0f, 1.0f}, {25.0f, -25.0f, 1.0f}, {25.0f, -25.0f, 1.0f}},
        {{25.0f, -25.0f, 1.5f}, {25.0f, -25.0f, 1.5f}, {25.0f, -25.0f, 1.5f}},
        {{30.0f, -20.0f, 2.0f}, {30.0f, -20.0f, 2.0f}, {30.0f, -20.0f, 2.0f}},
        {{30.0f, -20.0f, 2.5f}, {30.0f, -20.0f, 2.5f}, {30.0f, -20.0f, 2.5f}},
        {{35.0f, -15.0f, 3.0f}, {35.0f, -15.0f, 3.0f}, {35.0f, -15.0f, 3.0f}},
        {{35.0f, -15.0f, 3.0f}, {35.0f, -15.0f, 3.0f}, {35.0f, -15.0f, 3.0f}},
        {{45.0f, -10.0f, 4.0f}, {45.0f, -10.0f, 4.0f}, {45.0f, -10.0f, 4.0f}},
        {{45.0f, -10.0f, 4.0f}, {45.0f, -10.0f, 4.0f}, {45.0f, -10.0f, 4.0f}},
        {{45.0f, -10.0f, 4.0f}, {45.0f, -10.0f, 4.0f}, {45.0f, -10.0f, 4.0f}},
        {{45.0f, -10.0f, 4.0f}, {45.0f, -10.0f, 4.0f}, {45.0f, -10.0f, 4.0f}},
    },
    {
        {{35.0f, -20.0f, 2.0f}, {35.0f, -20.0f, 2.0f}, {35.0f, -20.0f, 2.0f}},
        {{35.0f, -20.0f, 2.5f}, {35.0f, -20.0f, 2.5f}, {35.0f, -20.0f, 2.5f}},
        {{40.0f, -15.0f, 3.0f}, {40.0f, -15.0f, 3.0f}, {40.0f, -15.0f, 3.0f}},
        {{40.0f, -15.0f, 3.5f}, {40.0f, -15.0f, 3.5f}, {40.0f, -15.0f, 3.5f}},
        {{45.0f, -10.0f, 4.0f}, {45.0f, -10.0f, 4.0f}, {45.0f, -10.0f, 4.0f}},
        {{45.0f, -5.0f, 4.5f}, {45.0f, -5.0f, 4.5f}, {45.0f, -5.0f, 4.5f}},
        {{50.0f, -5.0f, 5.0f}, {50.0f, -5.0f, 5.0f}, {50.0f, -5.0f, 5.0f}},
        {{50.0f, -5.0f, 5.0f}, {50.0f, -5.0f, 5.0f}, {50.0f, -5.0f, 5.0f}},
        {{50.0f, -5.0f, 5.0f}, {50.0f, -5.0f, 5.0f}, {50.0f, -5.0f, 5.0f}},
        {{50.0f, -5.0f, 5.0f}, {50.0f, -5.0f, 5.0f}, {50.0f, -5.0f, 5.0f}},
    },
};

// How far each racer stays behind the one in front, in chunks.
extern int g_racerDistances[OPPONENT_COUNT]; // 0x00516728

int FindOpponent(int object);                   // 0x0040b040
void RollCar(int object);                       // 0x00416a00
void PitchCar(int object);                      // 0x00416b10
void PutOnGround(int object);                   // 0x00416d50
int GetAngleTo(int object, Vector3 position);   // 0x00417d70
void Accelerate(int record);                    // 0x00417e70
void SteerWhileSliding(int record);             // 0x00418150

// FUNCTION: SPEL 0x00401080
void AiCar::ResetCar()
{
    m_unk0xb0 = 200.0f;
    m_slideTime = 0.0f;
    m_slideTurn = 0.0f;
    m_slideStart = 0.0f;
    m_unk0xa8 = 0;
    m_isStopped = 0;
    m_steer = 0.0f;
    m_unk0x8c = 0.0f;
    m_unk0x90 = 0.0f;
    m_gear = 0;
    m_unk0x94 = 0;
    m_skill = 0.0f;
    m_unk0xb8 = 1.0f;
}

// Which way the target is.
// FUNCTION: SPEL 0x004010c0
float GetTargetSide(int record)
{
    int object = g_aiRecords[record].m_object;
    int target = g_aiRecords[record].m_target;
    int bearing = GetBearing(object, g_objectTypes[g_objects[target].m_type].m_position);
    if (bearing < 2048.0f)
        return 20.0f;
    return -20.0f;
}

// Steers to a point. The original forgets the file and the line in the message.
// FUNCTION: SPEL 0x00401150
void CalculateStearing(int record, Vector3 position)
{
    int object;
    if (record < AI_RECORD_COUNT)
        object = g_aiRecords[record].m_object;
    else
        FatalError("Out of FSM array index. Function: CalculateStearing");
    int angle = GetAngleTo(object, position);
    float steer;
    if (angle > 200)
        steer = 100.0f;
    else if (angle < -200)
        steer = -100.0f;
    else
        steer = angle * 0.5f;
    g_aiRecords[record].m_steer = steer;
}

// The highest speed for a corner. The original reads m_character and does nothing with it. That it had the
// same formula for a novice, a normal and a skilled opponent is a guess.
// FUNCTION: SPEL 0x00401200
float GetCornerSpeed(int record, float angle)
{
    if (g_aiRecords[record].m_character & 1)
        return 70.0f - angle / g_aiRecords[record].m_skill;
    if (g_aiRecords[record].m_character & 2)
        return 70.0f - angle / g_aiRecords[record].m_skill;
    return 70.0f - angle / g_aiRecords[record].m_skill;
}

// How far an opponent is ahead of the player.
inline int GetChunksAhead(int record)
{
    int object = g_aiRecords[record].m_object;
    return GetChunkDifference(g_objects[object].m_chunk, g_objects[g_playerObject].m_chunk);
}

// The highest speed that an opponent may have now: it waits for a player who is far behind, and for
// the opponent behind it.
// FUNCTION: SPEL 0x00401230
float GetCatchUpSpeed(int record)
{
    float slowerFar[2] = {g_catchUpFar[0], g_catchUpFar[1]};
    float slowerClose[2] = {g_catchUpClose[0], g_catchUpClose[1]};
    int closeChunk;
    if (g_league == 0)
        closeChunk = (int)g_catchUpCloseChunk[0];
    else
        closeChunk = (int)g_catchUpCloseChunk[1];

    if (g_league != 2 && g_objects[g_playerObject].m_speed > g_catchUpSpeed &&
        GetChunksAhead(record) > g_catchUpFarChunk)
    {
        float speed = g_objects[g_playerObject].m_speed - slowerFar[g_league];
        if (speed < 10.0f)
            return 10.0f;
        return speed;
    }
    if (g_league != 2 && g_objects[g_playerObject].m_speed > g_catchUpSpeed &&
        GetChunksAhead(record) > closeChunk)
    {
        float speed = g_objects[g_playerObject].m_speed - slowerClose[g_league];
        if (speed < 10.0f)
            return 10.0f;
        return speed;
    }

    if (g_aiRecords[record].m_unk0x14 == 2)
        return g_aiCarData[g_racers[record].m_unk0x00].m_maxSpeed[1][5] - g_slowDownFactor;
    if (g_aiRecords[record].m_unk0x14 != 1 && g_racers[record].m_position < g_playerPosition)
    {
        for (int i = 0; i < g_opponentCount; i++)
        {
            if (g_racers[i].m_position == g_racers[record].m_position + 1)
            {
                if (g_objects[g_aiRecords[i].m_object].m_speed < 20.0f)
                    break;
                if (ChunkDistance(g_objects[g_aiRecords[record].m_object].m_chunk,
                                  g_objects[g_aiRecords[i].m_object].m_chunk) >
                    g_racerDistances[g_racers[i].m_position])
                    return g_objects[g_aiRecords[i].m_object].m_speed - 5.0f;
            }
        }
    }
    return FLT_MAX;
}

// Keeps the car at 40 m/s. The angle to the point is not used.
// FUNCTION: SPEL 0x00401520
void HoldSpeed(int record, Vector3 position)
{
    GetAngleTo(g_aiRecords[record].m_object, position);
    if (g_objects[g_aiRecords[record].m_object].m_speed < 40.0f)
    {
        g_aiRecords[record].m_unk0x8c += g_timing.GetElapsed() * 75.0f;
        if (g_aiRecords[record].m_unk0x8c > 100.0f)
            g_aiRecords[record].m_unk0x8c = 100.0f;
        g_aiRecords[record].m_unk0x90 = 0.0f;
    }
    else if (record < OPPONENT_COUNT)
    {
        g_aiRecords[record].m_unk0x90 += g_timing.GetElapsed() * 200.0f;
        if (g_aiRecords[record].m_unk0x90 > 100.0f)
            g_aiRecords[record].m_unk0x90 = 100.0f;
    }
    else
        g_objects[g_aiRecords[record].m_object].m_speed = 40.0f;
}

// Steers to a point and moves the car. Only a police car is put on the ground here.
// FUNCTION: SPEL 0x00401610
void MoveTo(int record, Vector3 position)
{
    int object = g_aiRecords[record].m_object;
    if (g_objectTypes[g_objects[object].m_type].m_angle < 0.0f)
        g_objectTypes[g_objects[object].m_type].m_angle += 4096.0f;
    if (g_objectTypes[g_objects[object].m_type].m_angle >= 4096.0f)
        g_objectTypes[g_objects[object].m_type].m_angle -= 4096.0f;
    Accelerate(record);
    CalculateStearing(record, position);
    SteerWhileSliding(record);
    RollCar(object);
    PitchCar(object);
    if (FindOpponent(object) == -1)
        PutOnGround(object);
}

// By how much the speed of an opponent changes with its lead over the player. The original lets six opponents
// through, but the tables have three. Nothing that was found calls it.
// FUNCTION: SPEL 0x00401700
float GetLeadFactor(int record)
{
    float easyAhead[LEAD_RACER_COUNT] = {0.95f, 0.92f, 0.9f};
    float ahead[LEAD_RACER_COUNT] = {1.02f, 1.01f, 1.0f};
    float easyBehind[LEAD_RACER_COUNT] = {1.0f, 0.98f, 0.95f};
    float behind[LEAD_RACER_COUNT] = {1.15f, 1.1f, 1.05f};
    float factor;
    if (record < OPPONENT_COUNT)
    {
        float lead =
            g_aiStates[g_objects[g_racers[record].m_object].m_ai].m_chunksDriven - g_playerChunksDriven;
        if (lead > 0.0f)
        {
            if (lead > 50.0f)
                lead = 50.0f;
            if (lead <= g_leadRules[g_unk0x0054cbc6][g_difficultyModifier][record].m_ahead)
            {
                if (g_unk0x0054cbc6 == 0)
                    factor = easyAhead[record];
                else
                    factor = ahead[record];
            }
            else
                factor = 1.0f - lead * g_leadRules[g_unk0x0054cbc6][g_difficultyModifier][record].m_change * 0.02f;
        }
        else
        {
            if (lead < -50.0f)
                lead = -50.0f;
            if (lead < g_leadRules[g_unk0x0054cbc6][g_difficultyModifier][record].m_behind)
                factor = 1.0f - lead * g_leadRules[g_unk0x0054cbc6][g_difficultyModifier][record].m_change * 0.02f;
            else
            {
                if (g_unk0x0054cbc6 == 0)
                    factor = easyBehind[record];
                else
                    factor = behind[record];
            }
        }
    }
    else
        factor = 1.0f;
    if (factor < 0.2f)
        return 0.2f;
    if (factor > 2.0f)
        return 2.0f;
    return factor;
}

// By its name; in fact, whether the throttle is not fully open.
// FUNCTION: SPEL 0x004018c0
int IsRacerBraking(int record)
{
    if (record < 0 || record >= g_opponentCount)
        FatalError("(%s):%d Illegal index (%d) in FSM passed to IsRacerBraking function", SOURCE, 719, record);
    if (g_aiRecords[record].m_unk0x8c != 100.0f)
        return 1;
    return 0;
}

// Opens the throttle or brakes for the lowest of these speeds: for the corner ahead, for the player
// far behind, for the traffic on the path, and for the target.
// FUNCTION: SPEL 0x00401910
void ControlSpeed(int record, int path)
{
    float speed = FLT_MAX;
    int object = g_aiRecords[record].m_object;
    int angle = abs(GetAngleTo(object, g_waypoints[LookAhead(object)].m_position));
    if (angle > 500)
        angle = 500;
    float limit = GetCornerSpeed(record, (float)angle);
    if (limit < speed)
        speed = limit;
    limit = GetCatchUpSpeed(record);
    if (limit < speed)
        speed = limit;
    if (speed > g_pathOptions[path].m_speed && g_aiRecords[record].m_stateTime >= 0.0f)
        speed = g_pathOptions[path].m_speed;
    if (g_aiRecords[record].m_state == 22 || g_aiRecords[record].m_state == 23)
        if (speed > g_objects[g_aiRecords[record].m_target].m_speed)
            speed = g_objects[g_aiRecords[record].m_target].m_speed;
    if (speed > g_objects[g_aiRecords[record].m_object].m_speed)
    {
        g_aiRecords[record].m_unk0x8c += g_timing.GetElapsed() * g_aiRecords[record].m_unk0xb0;
        if (g_aiRecords[record].m_unk0x8c > 100.0f)
            g_aiRecords[record].m_unk0x8c = 100.0f;
        g_aiRecords[record].m_unk0x90 = 0.0f;
    }
    else
    {
        g_aiRecords[record].m_unk0x90 += g_timing.GetElapsed() * 200.0f;
        if (g_aiRecords[record].m_unk0x90 > 100.0f)
            g_aiRecords[record].m_unk0x90 = 100.0f;
        g_aiRecords[record].m_unk0x8c = 0.0f;
    }
}

// FUNCTION: SPEL 0x00401ad0
void SteerTo(int record, Vector3 position)
{
    int object;
    if (record < AI_RECORD_COUNT)
        object = g_aiRecords[record].m_object;
    else
        FatalError("%s:%d Illegal entry %d in FSM table", SOURCE, 871, record);
    if (g_objectTypes[g_objects[object].m_type].m_angle >= 4096.0f)
        g_objectTypes[g_objects[object].m_type].m_angle -= 4096.0f;
    if (g_objectTypes[g_objects[object].m_type].m_angle < 0.0f)
        g_objectTypes[g_objects[object].m_type].m_angle += 4096.0f;
    int angle = GetAngleTo(object, position);
    float steer;
    if (angle > 200)
        steer = 100.0f;
    else if (angle < -200)
        steer = -100.0f;
    else
        steer = angle * 0.5f;
    g_aiRecords[record].m_steer = steer;
}

// FUNCTION: SPEL 0x00401c10
void DriveTo(int record, int path, Vector3 position)
{
    ControlSpeed(record, path);
    SteerTo(record, position);
}

// The driving of an AI car in each frame.
// FUNCTION: SPEL 0x00401c50
void DriveAiCar(int record)
{
    int object = g_aiRecords[record].m_object;
    if (g_aiRecords[record].m_unk0x64 <= 0.0f)
        SteerWhileSliding(record);
    else
    {
        g_objects[object].SlowSideways(0.25f);
        g_objects[object].SlowTurn(2.0f);
        g_aiRecords[record].m_unk0x64 -= (g_timing.GetElapsed()); // the brackets are needed for the match
    }
    Accelerate(record);
    RollCar(object);
    PitchCar(object);
    if (FindOpponent(object) == -1)
        PutOnGround(object);
    if (g_aiRecords[record].m_state != 10 && g_objects[object].m_speed < 0.0f)
        g_objects[object].m_speed = 0.0f;
}

// SYNTHETIC: SPEL 0x00401d70
// $CRT_CPP_Initializer
