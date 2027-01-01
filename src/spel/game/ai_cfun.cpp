// The conditions that the rules of the opponents and the police cars test. Original file:
// RED\Game\prog\ai_cfun.cpp. The ones before 0x00402320 lie between ai_carc.cpp and it, and those
// after 0x004026e0 between it and ai_cops.cpp, so for these the file is a guess.
// The names are ours. docs/reference/ai.md and cops.md have the tables of the rules.
//
// FatalError gets the path and the line of the original source, so they are written out here.
#include <iostream>

// GLOBAL: SPEL 0x005129c5
// _Ios_init

// GLOBAL: SPEL 0x005129c4
// _Wios_init

#include <math.h>
#include <stdlib.h>

#include "../dxdraw/initlib.h"
#include "../engine/ifc_main.h"
#include "../engine/object.h"
#include "../engine/timing.h"
#include "ai.h"
#include "plr_car.h"
#include "settings.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\ai_cfun.cpp"

// The settings of the AI, from intel.ini.
// GLOBAL: SPEL 0x00515860
float g_stopSpeed = 0.0f;

// GLOBAL: SPEL 0x00515864
float g_chaseTimeEasy = 0.0f;

// GLOBAL: SPEL 0x00515868
float g_chaseTimeHard = 0.0f;

// GLOBAL: SPEL 0x0051586c
int g_giveUpDistance = 0;

// GLOBAL: SPEL 0x00515870
int g_copsPerPlayerEasy = 0;

// GLOBAL: SPEL 0x00515874
int g_copsPerPlayerHard = 0;

// GLOBAL: SPEL 0x00515878
int g_copsPerRacer = 0;

// The speed limits of a road, the last for one without a limit.
// GLOBAL: SPEL 0x0051587c
float g_maxSpeeds[4] = {0.0f};

// The next three have a value for an easy and one for a normal race.
// GLOBAL: SPEL 0x0051588c
float g_catchUpClose[2] = {0.0f};

// GLOBAL: SPEL 0x00515894
float g_catchUpFar[2] = {0.0f};

// GLOBAL: SPEL 0x0051589c
float g_catchUpCloseChunk[2] = {0.0f};

// GLOBAL: SPEL 0x005158a4
float g_catchUpFarChunk = 0.0f;

// GLOBAL: SPEL 0x005158a8
float g_catchUpSpeed = 0.0f;

// GLOBAL: SPEL 0x005158ac
float g_slowDownFactor = 0.0f;

// GLOBAL: SPEL 0x005158b0
float g_speedUpFactor = 0.0f;

int GetWaypointLink(int waypoint, int link); // 0x004146e0
bool IsPlayerOnWaypoint(int waypoint);       // 0x00414940
void SayCopGaveUp(int object);               // 0x004283e0

// The direction in which the object sees the point: 4096 is a full turn. The divisor never
// becomes 0.
// FUNCTION: SPEL 0x00401e20
int GetBearing(int object, Vector3 position)
{
    float x, z, angle, bearing;
    if (g_objectTypes[g_objects[object].m_type].m_angle >= 4096.0f)
        g_objectTypes[g_objects[object].m_type].m_angle -= 4096.0f;
    if (g_objectTypes[g_objects[object].m_type].m_angle < 0.0f)
        g_objectTypes[g_objects[object].m_type].m_angle += 4096.0f;
    x = position.x - g_objectTypes[g_objects[object].m_type].m_position.x;
    z = position.z - g_objectTypes[g_objects[object].m_type].m_position.z;
    if (x == 0.0f)
        x = 0.1f;
    else if (x > 0.0f && x < 0.1f)
        x = 0.1f;
    else if (x < 0.0f && x > -0.1f)
        x = -0.1f;
    Log("delta x:%f z:%f\n", x, z);
    angle = (float)atan(z / x) * 0.15915494f; // 1 / (2 * pi)
    angle = angle * 4096.0f;
    Log("hoek: %f\n", angle);
    if (x > 0.0f)
        bearing = angle + 3072.0f;
    else
        bearing = angle + 1024.0f;
    bearing -= g_objectTypes[g_objects[object].m_type].m_angle;
    Log("Diff: %f\n", bearing);
    if (bearing > 4096.0f)
        bearing -= 4096.0f;
    if (bearing < 0.0f)
        bearing += 4096.0f;
    Log("Diff: %f\n", bearing);
    return (int)bearing;
}

// Whether the leader of the race sees the player close behind it, and has not timed out. The player
// becomes its target.
// FUNCTION: SPEL 0x00402050
int IsPlayerBehindLeader(int record)
{
    if (g_aiRecords[record].m_unk0x58 > 1.0f)
    {
        g_aiRecords[record].m_unk0x58 = 0.0f;
        return 0;
    }
    int object = g_aiRecords[record].m_object;
    float player[3];
    player[0] = g_objectTypes[g_objects[g_playerObject].m_type].m_position.x;
    player[1] = g_objectTypes[g_objects[g_playerObject].m_type].m_position.y;
    player[2] = g_objectTypes[g_objects[g_playerObject].m_type].m_position.z;
    float x = g_objectTypes[g_objects[object].m_type].m_position.x - player[0];
    float z = g_objectTypes[g_objects[object].m_type].m_position.z - player[2];
    if (z * z + x * x < 10000.0f)
    {
        int bearing = GetBearing(object, player);
        if (bearing > 1500 && bearing < 2500 && g_racers[record].m_position == 0)
        {
            g_aiRecords[record].m_target = g_playerObject;
            return 1;
        }
    }
    return 0;
}

// Now and then, for the racer in front when it drives 30 m/s or more.
// FUNCTION: SPEL 0x00402170
int IsRandomMoment(int record)
{
    if (!g_racers[record].m_position && g_objects[g_aiRecords[record].m_object].m_speed >= 30.0f)
    {
        float chance = g_timing.GetElapsed() * 50.0f;
        if (rand() % 100 < chance && g_aiRecords[record].m_unk0x58 < 1.0f)
            return 1;
        g_aiRecords[record].m_unk0x58 = 0.0f;
    }
    return 0;
}

// Whether the target is straight ahead. The height is never filled in.
// FUNCTION: SPEL 0x00402220
int IsTargetAhead(int record)
{
    int object = g_aiRecords[record].m_object;
    int target = g_aiRecords[record].m_target;
    Vector3 position;
    position.x = g_objectTypes[g_objects[target].m_type].m_position.x;
    position.y = g_objectTypes[g_objects[target].m_type].m_position.z;
    int bearing = GetBearing(object, position);
    if (bearing > 1700 && bearing < 2300)
        return 1;
    return 0;
}

// FUNCTION: SPEL 0x004022c0
int HasTargetStopped(int record)
{
    int target = g_aiRecords[record].m_target;
    float x = g_objects[target].m_speed;
    float z = g_objects[target].m_sideSpeed;
    if (z * z + x * x < 20.0f)
        return 1;
    return 0;
}

// Whether the target stands still close by. A racer that is already caught does not count.
// FUNCTION: SPEL 0x00402320
int IsTargetCaught(int record)
{
    int target = g_aiRecords[record].m_target;
    if (target == g_playerObject)
    {
        if (g_gameState == 3)
            return 0;
    }
    else
    {
        int i;
        for (i = 0; i < g_opponentCount; i++)
            if (g_aiRecords[i].m_object == target)
                break;
        if (i == g_opponentCount)
            FatalError("Racer not found! File:%s Line:%d", SOURCE, 365);
        else if (g_aiRecords[i].m_state == 9)
            return 0;
    }
    if ((float)(fabs(g_objects[target].m_sideSpeed) + fabs(g_objects[target].m_speed)) < g_stopSpeed)
    {
        ObjectType* a = &g_objectTypes[g_objects[g_aiRecords[record].m_object].m_type];
        ObjectType* b = &g_objectTypes[g_objects[g_aiRecords[record].m_target].m_type];
        float x = a->m_position.x - b->m_position.x;
        float z = a->m_position.z - b->m_position.z;
        if (z * z + x * x < 5000.0f)
            return 1;
    }
    return 0;
}

// Counts 4 seconds, then switches the siren off.
// FUNCTION: SPEL 0x00402450
int IsHoldOver(int record)
{
    if (g_aiRecords[record].m_unk0x58 < 4.0f)
    {
        g_aiRecords[record].m_unk0x58 += g_timing.GetElapsed();
        return 0;
    }
    g_aiRecords[record].m_unk0x58 = 0.0f;
    SetSiren(g_aiRecords[record].m_object, 0);
    return 1;
}

// Whether a racer is too far from the player: 2 when it is ahead, else 1, or 3 on hard. For a
// police car: whether it lost its target.
// FUNCTION: SPEL 0x004024b0
int IsTooFar(int record)
{
    float distances[4] = {20000000.0f, 20000000.0f, 17500000.0f, 15000000.0f};
    if (record < 0)
        FatalError("%s (%d) Invalid racer index (%d).", SOURCE, 468, record);
    if (record < OPPONENT_COUNT)
    {
        ObjectType* a = &g_objectTypes[g_objects[g_aiRecords[record].m_object].m_type];
        ObjectType* b = &g_objectTypes[g_objects[g_playerObject].m_type];
        float x = a->m_position.x - b->m_position.x;
        float z = a->m_position.z - b->m_position.z;
        if (z * z + x * x > distances[g_racers[record].m_position])
        {
            if (g_racers[record].m_position < g_playerPosition)
                return 2;
            if (g_unk0x0054cbc6)
                return 3;
            return 1;
        }
    }
    else
    {
        ObjectType* a = &g_objectTypes[g_objects[g_aiRecords[record].m_object].m_type];
        ObjectType* b = &g_objectTypes[g_objects[g_aiRecords[record].m_target].m_type];
        float x = a->m_position.x - b->m_position.x;
        float z = a->m_position.z - b->m_position.z;
        if (z * z + x * x > 20000000.0f)
        {
            SetSiren(g_aiRecords[record].m_object, 0);
            return 1;
        }
    }
    return 0;
}

// FUNCTION: SPEL 0x00402650
int IsNearPlayer(int record)
{
    ObjectType* a = &g_objectTypes[g_objects[g_aiRecords[record].m_object].m_type];
    ObjectType* b = &g_objectTypes[g_objects[g_playerObject].m_type];
    float x = a->m_position.x - b->m_position.x;
    float z = a->m_position.z - b->m_position.z;
    if (z * z + x * x < 15000000.0f)
        return 1;
    return 0;
}

// FUNCTION: SPEL 0x004026e0
int IsTargetOnWrongSide(int record)
{
    return !IsOnOwnSide(g_aiRecords[record].m_target);
}

// Whether the target drives forward on its own side, less than two chunks away.
// FUNCTION: SPEL 0x00402710
int IsTargetBackOnOwnSide(int record)
{
    if (IsOnOwnSide(g_aiRecords[record].m_target))
    {
        int chunk = g_objects[g_aiRecords[record].m_object].m_chunk;
        int targetChunk = g_objects[g_aiRecords[record].m_target].m_chunk;
        if (abs(ChunkDistance(chunk, targetChunk)) < 2 && g_objects[g_aiRecords[record].m_target].m_speed > 0.0f)
            return 1;
    }
    return 0;
}

// Whether the police car gives up: the chase took too long or the target is too far away.
// FUNCTION: SPEL 0x004027b0
int GivesUp(int record)
{
    float time;
    if (!g_unk0x0054cbc6)
        time = g_chaseTimeEasy;
    else
        time = g_chaseTimeHard;
    g_aiRecords[record].m_unk0x58 += g_timing.GetElapsed();
    if (g_aiRecords[record].m_unk0x58 > time)
    {
        g_aiRecords[record].m_unk0x58 = 0.0f;
        SetSiren(g_aiRecords[record].m_object, 0);
        SayCopGaveUp(g_aiRecords[record].m_target);
        return 1;
    }
    if (ChunkDistance(g_objects[g_aiRecords[record].m_object].m_chunk, g_objects[g_aiRecords[record].m_target].m_chunk) > g_giveUpDistance)
    {
        SayCopGaveUp(g_aiRecords[record].m_target);
        return 1;
    }
    return 0;
}

// Stops the car when it hardly moves.
// FUNCTION: SPEL 0x00402890
int StopWhenSlow(int record)
{
    if (g_objects[g_aiRecords[record].m_object].m_speed <= 5.0f)
    {
        g_objects[g_aiRecords[record].m_object].m_speed = 0.0f;
        g_objects[g_aiRecords[record].m_object].m_sideSpeed = 0.0f;
        g_objects[g_aiRecords[record].m_object].m_turnSpeed = 0.0f;
        return 1;
    }
    return 0;
}

// FUNCTION: SPEL 0x00402920
int IsTargetFacingBack(int record)
{
    int target = g_aiRecords[record].m_target;
    int waypoint = g_objects[target].m_waypoint;
    if (GetWaypointDirection(target, waypoint) == -1 && !IsTargetOnWrongSide(record))
        return 1;
    return 0;
}

// FUNCTION: SPEL 0x00402970
int IsTargetGoingBack(int record)
{
    if (g_objects[g_aiRecords[record].m_target].m_speed < 0.0f)
        return 1;
    return 0;
}

// FUNCTION: SPEL 0x004029b0
int IsStuckBehindTarget(int record)
{
    if (g_aiRecords[record].m_stateTime > 2.0f)
    {
        if (g_objects[g_aiRecords[record].m_target].m_speed > 10.0f)
            return 1;
    }
    else
        g_aiRecords[record].m_stateTime = 0.0f;
    return 0;
}

// FUNCTION: SPEL 0x00402a10
int CheckTargetOnWrongSide(int record)
{
    return IsTargetOnWrongSide(record) != 0;
}

// FUNCTION: SPEL 0x00402a30
int IsStuck(int record)
{
    if (g_aiRecords[record].m_stateTime > 2.0f)
        return 1;
    return 0;
}

// FUNCTION: SPEL 0x00402a60
int IsTargetFacingForward(int record)
{
    int target = g_aiRecords[record].m_target;
    int waypoint = g_objects[target].m_waypoint;
    if (!IsTargetOnWrongSide(record) && GetWaypointDirection(target, waypoint) == 1)
        return 1;
    return 0;
}

// As IsTargetAhead, but closer to straight ahead.
// FUNCTION: SPEL 0x00402ab0
int IsTargetRightAhead(int record)
{
    int object = g_aiRecords[record].m_object;
    int target = g_aiRecords[record].m_target;
    Vector3 position;
    position.x = g_objectTypes[g_objects[target].m_type].m_position.x;
    position.y = g_objectTypes[g_objects[target].m_type].m_position.z;
    int bearing = GetBearing(object, position);
    if (bearing > 1948 && bearing < 2148)
        return 1;
    return 0;
}

// FUNCTION: SPEL 0x00402b50
int IsAheadOfTarget(int record)
{
    return IsMovedForward(g_objects[g_aiRecords[record].m_target].m_chunk, g_objects[g_aiRecords[record].m_object].m_chunk) != 0;
}

// FUNCTION: SPEL 0x00402ba0
int Always(int record)
{
    return 1;
}

// After 2.5 seconds of getting loose the car drives on.
// FUNCTION: SPEL 0x00402bb0
int IsLoose(int record)
{
    if (g_aiRecords[record].m_unk0x60 > 2.5f)
    {
        g_aiRecords[record].m_unk0x90 = 0.0f;
        g_aiRecords[record].m_unk0x8c = 100.0f;
        g_aiRecords[record].m_stateTime = -5.0f;
        return 1;
    }
    return 0;
}

// Picks how a racer behaves to the player: 1 irritating, 2 aggressive, 3 and 4 pushing from
// one side or the other, 0 as usual.
// FUNCTION: SPEL 0x00402c00
int GetWantedBehavior(int record)
{
    int object = g_aiRecords[record].m_object;
    int character = g_aiRecords[record].m_character;
    if (character & 8)
    {
        if (GetChunkDifference(g_objects[object].m_chunk, g_objects[g_playerObject].m_chunk) > -2 &&
            GetChunkDifference(g_objects[object].m_chunk, g_objects[g_playerObject].m_chunk) <= 7 &&
            g_playerPosition > g_racers[record].m_position)
        {
            g_aiRecords[record].m_target = g_playerObject;
            return 1;
        }
    }
    else if (character & 0x10)
    {
        if (g_objects[g_playerObject].m_chunk == g_objects[object].m_chunk)
        {
            int bearing = GetBearing(object, g_objectTypes[g_objects[g_playerObject].m_type].m_position);
            if (bearing < 1324)
            {
                g_aiRecords[record].m_target = g_playerObject;
                return 2;
            }
            if (bearing > 2772)
            {
                g_aiRecords[record].m_target = g_playerObject;
                return 2;
            }
        }
    }
    else if (character & 0x20)
    {
        if (g_objects[object].m_chunk == g_objects[g_playerObject].m_chunk && g_objects[g_playerObject].m_speed > 35.0f)
        {
            int bearing = GetBearing(object, g_objectTypes[g_objects[g_playerObject].m_type].m_position);
            if (bearing > 512 && bearing < 1536)
            {
                g_aiRecords[record].m_unk0x58 = 0.0f;
                g_aiRecords[record].m_target = g_playerObject;
                return 3;
            }
            if (bearing > 2560 && bearing < 3584)
            {
                g_aiRecords[record].m_unk0x58 = 0.0f;
                g_aiRecords[record].m_target = g_playerObject;
                return 4;
            }
        }
    }
    return 0;
}

// FUNCTION: SPEL 0x00402e40
int KeepsBehavior(int record)
{
    int character = g_aiRecords[record].m_character;
    int object = g_aiRecords[record].m_object;
    if (character & 8)
    {
        if (ChunkDistance(g_objects[object].m_chunk, g_objects[g_playerObject].m_chunk) > 0 &&
            ChunkDistance(g_objects[object].m_chunk, g_objects[g_playerObject].m_chunk) <= 5 &&
            g_playerPosition > g_racers[record].m_position)
            return 1;
    }
    else if (character & 0x10)
    {
        int waypoint = g_objects[object].m_waypoint;
        int link = GetWaypointLink(waypoint, 7);
        if (link != -1 && IsPlayerOnWaypoint(link) == true)
            return 1;
        link = GetWaypointLink(waypoint, 6);
        if (link != -1 && IsPlayerOnWaypoint(link) == true)
            return 1;
    }
    else if (character & 0x20)
    {
        int target = g_aiRecords[record].m_target;
        if (g_objects[target].m_speed >= 30.0f && abs(ChunkDistance(g_objects[object].m_chunk, g_objects[target].m_chunk)) <= 1)
        {
            int bearing = GetBearing(object, g_objectTypes[g_objects[g_aiRecords[record].m_target].m_type].m_position);
            if ((bearing > 512 && bearing < 1536) || (bearing > 2560 && bearing < 3584))
                return 1;
        }
    }
    return 0;
}

// Whether the police car drove too far past its target. The step 6 of a tactic is a road block.
// FUNCTION: SPEL 0x00403030
int IsPastTarget(int record)
{
    int object = g_aiRecords[record].m_object;
    int target = g_aiRecords[record].m_target;
    if (GetChunkDifference(g_objects[object].m_chunk, g_objects[target].m_chunk) > 3 &&
        g_aiRecords[record].m_tactic[g_aiRecords[record].m_step].m_code != 6)
        return 1;
    return 0;
}

// FUNCTION: SPEL 0x004030a0
int IsTacticDone(int record)
{
    return g_aiRecords[record].m_tactic[g_aiRecords[record].m_step].m_code == -1;
}

// FUNCTION: SPEL 0x004030d0
int IsFarFromPlayer(int record)
{
    int object = g_aiRecords[record].m_object;
    return ChunkDistance(g_objects[object].m_chunk, g_objects[g_playerObject].m_chunk) > 30;
}

// FUNCTION: SPEL 0x00403120
int IsStuckWhileTargetDrives(int record)
{
    if (g_aiRecords[record].m_stateTime > 2.0f)
    {
        if (g_objects[g_aiRecords[record].m_target].m_speed > 20.0f)
            return 1;
        g_aiRecords[record].m_stateTime = 0.0f;
    }
    return 0;
}

// FUNCTION: SPEL 0x00403180
int IsFarFromTarget(int record)
{
    return abs(GetChunkDifference(g_objects[g_aiRecords[record].m_object].m_chunk, g_objects[g_aiRecords[record].m_target].m_chunk)) > 50;
}

// SYNTHETIC: SPEL 0x004031e0
// $CRT_CPP_Initializer
