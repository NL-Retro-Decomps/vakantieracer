// The opponents and the police cars. Original file: RED\Game\prog\ai_new.cpp. The names are ours.
// The start-up functions of ai_main.CPP (0x00409e80) and of this file (0x0040b080) mark where its
// functions begin and end. docs/reference/ai.md describes the triggers.
#include <iostream>

// GLOBAL: SPEL 0x005158b5
// _Ios_init

// GLOBAL: SPEL 0x005158b4
// _Wios_init

#include "../dxdraw/initlib.h"
#include "../engine/object.h"
#include "../engine/waypoint.h"
#include "ai.h"
#include "ai_main.h"
#include "ai_radio.h"
#include "car_race.h"
#include "plr_car.h"
#include "plr_main.h"
#include "settings.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\ai_new.cpp"

int GetWaypointPosition(int waypoint, Vector3* position); // 0x00414000

// The conditions of the rules. All but HasCaughtTarget lie in ai_cfun.cpp.
int Always(int record);
int GetWantedBehavior(int record);
int HasCaughtTarget(int record); // 0x004055c0
int IsFarFromPlayer(int record);
int IsFarFromTarget(int record);
int IsHoldOver(int record);
int IsLoose(int record);
int IsPastTarget(int record);
int IsStuck(int record);
int IsStuckWhileTargetDrives(int record);
int IsTacticDone(int record);
int KeepsBehavior(int record);

int SetOpponentRule(int index, int from, int to, int value, int (*condition)(int record)); // 0x00406190
int SetCopRule(int index, int from, int to, int value, int (*condition)(int record));      // 0x004061d0

// What a car does in each state.
void StandStill(int record);         // 0x00405850
void EndChase(int record);           // 0x00405520
void Arrest(int record);             // 0x00405780
void GiveUp(int record);             // 0x00405410
void RunTactic(int record);          // 0x004052d0
void DriveOff(int record);           // 0x00405430
void HoldRoadBlock(int record);      // 0x00405680
void DriveRacerNormally(int record); // 0x0040f190
void FollowWayOfTarget(int record);  // 0x0040f1a0
void RollToStop(int record);         // 0x0040f280
void StayWithTarget(int record);     // 0x0040f3a0
void RollAndTurn(int record);        // 0x0040f5a0
void FollowPath(int record);         // 0x0040f630
void DriveRacer(int record);         // 0x00410250
void GetUnstuck(int record);         // 0x004102d0
void IrritatePlayer(int record);     // 0x004103c0
void AttackPlayer(int record);       // 0x00410450
void PushPlayer(int record);         // 0x004105f0
void WaitForStart(int record);       // 0x00410930

void UpdateChunksDriven(int record);                                    // 0x0040df70
int StartChase(int cop, int target);                                    // 0x004062a0
void FindLastTriggers(int object, int* speedTrigger, int* laneTrigger); // 0x00409780
void ReadCopTactics();                                                  // 0x00403ef0
void ReadRacerSettings();                                               // 0x0040fe90
int ClearWays();                                                        // 0x00413af0

// GLOBAL: SPEL 0x005166c8
int g_opponentCount;

// SYNTHETIC: SPEL 0x0040b080
// $CRT_CPP_Initializer

// Whether a point lies behind a car, seen along the road.
// FUNCTION: SPEL 0x00409f80
int IsBehind(int object, Vector3 position)
{
    int waypoint = g_objects[object].m_waypoint;
    int next;
    if ((next = g_waypoints[waypoint].m_unk0x14) < 0 && (next = g_waypoints[waypoint].m_unk0x1c) < 0 &&
        (next = g_waypoints[waypoint].m_unk0x18) < 0 && (next = g_waypoints[waypoint].m_behind) < 0)
    {
        int bearing = GetBearing(object, position);
        return bearing >= 1024 && bearing < 3072;
    }
    Vector3 direction, point;
    GetWaypointPosition(next, &point);
    direction.x = point.x;
    direction.z = point.z;
    GetWaypointPosition(waypoint, &point);
    direction.x -= point.x;
    direction.z -= point.z;
    float x = position.x - g_objectTypes[g_objects[object].m_type].m_position.x;
    float z = position.z - g_objectTypes[g_objects[object].m_type].m_position.z;
    float length = sqrtf(x * x + z * z);
    float dot = x * direction.x + z * direction.z;
    return dot / (length + sqrtf(direction.x * direction.x + direction.z * direction.z)) < 0.0f;
}

// The bits 0x80 and 0x100 of m_character make an opponent better in the second and the last lap.
// FUNCTION: SPEL 0x0040a0e0
void HandleRacerTrigger(int record, int trigger)
{
    int object = g_aiRecords[record].m_object;
    switch (trigger)
    {
    case 14:
        if (g_stages[g_stage].m_isCity == 0)
        {
            g_racers[record].m_isFinished = 1;
            StopOpponentTimer(object);
            g_aiRecords[record].m_state = 9;
            return;
        }
        if (g_aiRecords[record].m_lapTrigger == 15 && g_aiRecords[record].m_previousChunk < g_objects[object].m_chunk)
        {
            g_aiRecords[record].m_lapCount++;
            g_aiRecords[record].m_lapTrigger = 14;
            if (g_aiRecords[record].m_lapCount >= g_lapCount)
            {
                g_racers[record].m_isFinished = 1;
                StopOpponentTimer(g_aiRecords[record].m_object);
                g_aiRecords[record].m_state = 9;
            }
            if (g_aiRecords[record].m_lapCount == 1 && g_aiRecords[record].m_character & 0x80)
                g_aiRecords[record].m_skill += 3.0f;
            if (g_aiRecords[record].m_lapCount == g_lapCount - 1 && g_aiRecords[record].m_character & 0x100)
                g_aiRecords[record].m_skill += 3.0f;
            return;
        }
        g_aiRecords[record].m_lapTrigger = 14;
        break;
    case 15:
        g_aiRecords[record].m_lapTrigger = 15;
        break;
    case 4:
        g_aiRecords[record].m_maxSpeed = g_maxSpeeds[0];
        break;
    case 5:
        g_aiRecords[record].m_maxSpeed = g_maxSpeeds[1];
        break;
    case 6:
        g_aiRecords[record].m_maxSpeed = g_maxSpeeds[2];
        break;
    case 8:
        g_aiRecords[record].m_maxSpeed = g_maxSpeeds[3];
        break;
    }
}

// A police car stops at the finish of a motorway.
// FUNCTION: SPEL 0x0040a2b0
void HandleCopTrigger(int record, int trigger)
{
    if (trigger >= 14 && trigger <= 15 && !g_stages[g_stage].m_isCity)
        g_aiRecords[record].m_state = 9;
}

// FUNCTION: SPEL 0x0040a2f0
void CheckRacerTriggers(int record)
{
    int chunk = g_objects[g_aiRecords[record].m_object].m_chunk;
    for (int i = 0; i < 2; i++)
        HandleRacerTrigger(record, g_chunks[chunk].m_triggers[i]);
    HandleRacerTrigger(record, g_waypoints[g_objects[g_aiRecords[record].m_object].m_waypoint].m_type);
}

// FUNCTION: SPEL 0x0040a390
void CheckCopTriggers(int record)
{
    if (g_gameState == 3 || g_gameState == 6)
        SetSiren(g_aiRecords[record].m_object, 0);
    int chunk = g_objects[g_aiRecords[record].m_object].m_chunk;
    for (int i = 0; i < 2; i++)
        HandleCopTrigger(record, g_chunks[chunk].m_triggers[i]);
    HandleCopTrigger(record, g_waypoints[g_objects[g_aiRecords[record].m_object].m_waypoint].m_type);
}

// Does what the state of a car asks for, and looks at the triggers in the road. The name is the
// one in the message.
// FUNCTION: SPEL 0x0040a450
void HandleAIObject(int record)
{
    if (!g_isRaceRunning || !g_isRunning)
        return;
    if (record < 0)
        FatalError("(%s):%d. Illegal entry in FSM Table", SOURCE, 415);
    switch (g_aiRecords[record].m_state)
    {
    case 0:
    case 1:
        DriveRacer(record);
        break;
    case 3:
        DriveRacerNormally(record);
        break;
    case 2:
        FollowWayOfTarget(record);
        break;
    case 9:
        RollToStop(record);
        break;
    case 4:
        StayWithTarget(record);
        break;
    case 10:
        GetUnstuck(record);
        break;
    case 6:
        StandStill(record);
        break;
    case 7:
        WaitForStart(record);
        break;
    case 8:
        EndChase(record);
        return;
    case 5:
        Arrest(record);
        break;
    case 15:
        GiveUp(record);
        break;
    case 19:
        FollowPath(record);
        break;
    case 20:
        IrritatePlayer(record);
        break;
    case 21:
        AttackPlayer(record);
        break;
    case 22:
    case 23:
        PushPlayer(record);
        break;
    case 24:
        RunTactic(record);
        break;
    case 18:
        RollAndTurn(record);
        break;
    case 25:
        DriveOff(record);
        break;
    case 26:
        HoldRoadBlock(record);
        if (g_aiRecords[record].m_object == -1)
            return;
        break;
    default:
        FatalError("Illegal state. Function: HandleAIObject");
        break;
    }
    if (g_aiRecords[record].m_object >= 0)
        UpdateChunksDriven(record);
    if (record < OPPONENT_COUNT)
        CheckRacerTriggers(record);
    else
        CheckCopTriggers(record);
}

// How many cars have this place in the race, less one.
// FUNCTION: SPEL 0x0040a610
int CountSharedPosition(int position)
{
    int count = 0;
    for (int i = 0; i < g_opponentCount; i++)
        if (position == g_racers[i].m_position)
            count++;
    if (position == g_playerPosition)
        count++;
    if (count <= 1)
        return 0;
    return count - 1;
}

// Gives every car its place in the race, and lets the radio say which opponent passed the player or was
// passed. The row of the player in g_pastPlaces goes by the car, those of the opponents by their number.
// FUNCTION: SPEL 0x0040a650
void UpdatePlaces()
{
    int i;
    int last = g_playerPosition;
    if (!g_hasOpponents)
    {
        g_playerPosition = 0;
        return;
    }
    if (!g_isFinished)
    {
        g_playerPosition = 0;
        for (i = 0; i < g_opponentCount; i++)
        {
            if (g_playerChunksDriven < g_aiStates[g_objects[g_racers[i].m_object].m_ai].m_chunksDriven)
                g_playerPosition++;
            else if (g_playerChunksDriven == g_aiStates[g_objects[g_racers[i].m_object].m_ai].m_chunksDriven)
            {
                if (!IsBehind(g_playerObject, g_objectTypes[g_objects[g_aiRecords[i].m_object].m_type].m_position))
                    g_playerPosition++;
            }
        }
    }
    for (i = 0; i < g_opponentCount; i++)
    {
        if (!g_racers[i].m_isFinished)
        {
            g_racers[i].m_position = 0;
            int object = g_aiRecords[i].m_object;
            for (int j = 0; j < g_opponentCount; j++)
            {
                if (j != i)
                {
                    if (g_aiStates[g_objects[g_racers[i].m_object].m_ai].m_chunksDriven <
                             g_aiStates[g_objects[g_racers[j].m_object].m_ai].m_chunksDriven)
                        g_racers[i].m_position++;
                    else if (g_aiStates[g_objects[g_racers[i].m_object].m_ai].m_chunksDriven ==
                             g_aiStates[g_objects[g_racers[j].m_object].m_ai].m_chunksDriven)
                    {
                        if (!IsBehind(object, g_objectTypes[g_objects[g_aiRecords[j].m_object].m_type].m_position))
                            g_racers[i].m_position++;
                    }
                }
            }
            if (g_racers[i].m_position >= g_playerPosition)
                g_racers[i].m_position++;
        }
    }
    if (g_playerPosition > last)
    {
        for (i = 0; i < g_opponentCount; i++)
            if (g_racers[i].m_position == g_playerPosition - 1)
                g_copRadio.Say(7, g_aiRecords[i].m_object);
    }
    else if (g_playerPosition < last)
    {
        for (i = 0; i < g_opponentCount; i++)
            if (g_racers[i].m_position == g_playerPosition + 1)
                g_copRadio.Say(8, g_aiRecords[i].m_object);
    }
    float part = g_playerChunksDriven * 100 / (g_lapCount * g_chunkCount) * 0.2f;
    if (g_pastPlaces[g_playerCar][(int)part] == -1)
        g_pastPlaces[g_playerCar][(int)part] = g_playerPosition;
}

// The opponent one place behind the player, or -1.
// FUNCTION: SPEL 0x0040a980
int GetObjectBehindPlayer()
{
    int i;
    for (i = 0; g_racers[i].m_position != g_playerPosition + 1 && i < g_opponentCount; i++)
        ;
    if (i != g_opponentCount)
        return g_aiRecords[i].m_object;
    return -1;
}

// The places of the opponents.
// FUNCTION: SPEL 0x0040a9d0
void RankRacers()
{
    for (int i = 0; i < g_opponentCount; i++)
    {
        if (!g_racers[i].m_isFinished)
        {
            Vector3 place;
            int position = 0;
            int own = g_aiStates[g_objects[g_racers[i].m_object].m_ai].m_chunksDriven;
            if (g_playerChunksDriven > own)
                position = 1;
            else if (g_playerChunksDriven == own)
            {
                place.x = g_objectTypes[g_objects[g_playerObject].m_type].m_position.x;
                place.z = g_objectTypes[g_objects[g_playerObject].m_type].m_position.z;
                if (!IsBehind(g_aiRecords[i].m_object, place))
                    position = 1;
            }
            for (int j = 0; j < g_opponentCount; j++)
                if (j != i)
                {
                    int other = g_aiStates[g_objects[g_racers[j].m_object].m_ai].m_chunksDriven;
                    int own = g_aiStates[g_objects[g_racers[i].m_object].m_ai].m_chunksDriven;
                    if (other > own)
                        position++;
                    else if (other == own)
                    {
                        place.x = g_objectTypes[g_objects[g_aiRecords[j].m_object].m_type].m_position.x;
                        place.z = g_objectTypes[g_objects[g_aiRecords[j].m_object].m_type].m_position.z;
                        if (!IsBehind(g_aiRecords[i].m_object, place))
                            position++;
                    }
                }
            g_racers[i].m_position = position;
        }
    }
}

// A police car starts to chase an opponent or the player who drives too fast, two chunks behind it.
// FUNCTION: SPEL 0x0040abe0
void FindSpeeder(int object)
{
    int speedTrigger, laneTrigger, i;
    int chunk = g_objects[object].m_chunk - 2;
    if (chunk < 0)
        chunk += g_chunkCount;
    for (i = OPPONENT_COUNT; i < AI_RECORD_COUNT; i++)
        if (g_aiRecords[i].m_object == object)
            return;
    for (i = 0; i < g_opponentCount; i++)
        if (chunk == g_objects[g_aiRecords[i].m_object].m_chunk &&
            g_aiRecords[i].m_maxSpeed <= g_objects[g_aiRecords[i].m_object].m_speed)
        {
            StartChase(object, g_aiRecords[i].m_object);
            return;
        }
    if (chunk == g_playerChunk)
    {
        FindLastTriggers(object, &speedTrigger, &laneTrigger);
        if (speedTrigger == 0)
            return;
        switch (speedTrigger)
        {
        case 4:
            if (g_objects[g_playerObject].m_speed > g_maxSpeeds[0])
                StartChase(object, g_playerObject);
            break;
        case 5:
            if (g_objects[g_playerObject].m_speed > g_maxSpeeds[1])
                StartChase(object, g_playerObject);
            break;
        case 6:
            if (g_objects[g_playerObject].m_speed > g_maxSpeeds[2])
                StartChase(object, g_playerObject);
            break;
        case 8:
            if (g_objects[g_playerObject].m_speed > g_maxSpeeds[3])
                StartChase(object, g_playerObject);
            break;
        }
    }
}

// When an opponent goes from one state to another.
// FUNCTION: SPEL 0x0040add0
void SetOpponentRules()
{
    SetOpponentRule(0, 0, 10, 1, IsStuck);
    SetOpponentRule(1, 10, 0, 1, IsLoose);
    SetOpponentRule(2, 0, 20, 1, GetWantedBehavior);
    SetOpponentRule(3, 20, 0, 0, KeepsBehavior);
    SetOpponentRule(4, 0, 21, 2, GetWantedBehavior);
    SetOpponentRule(5, 21, 0, 0, KeepsBehavior);
    SetOpponentRule(6, 0, 22, 3, GetWantedBehavior);
    SetOpponentRule(7, 22, 0, 0, KeepsBehavior);
    SetOpponentRule(8, 0, 23, 4, GetWantedBehavior);
    SetOpponentRule(9, 23, 0, 0, KeepsBehavior);
    SetOpponentRule(10, 7, 0, 1, IsHoldOver);
}

// The same for the police cars.
// FUNCTION: SPEL 0x0040aea0
void SetCopRules()
{
    SetCopRule(0, 24, 10, 1, IsStuckWhileTargetDrives);
    SetCopRule(1, 10, 24, 1, IsLoose);
    SetCopRule(2, 24, 18, 1, IsPastTarget);
    SetCopRule(3, 18, 24, 0, IsPastTarget);
    SetCopRule(4, 24, 15, 1, IsTacticDone);
    SetCopRule(5, 25, 8, 1, IsFarFromPlayer);
    SetCopRule(6, 24, 5, 1, HasCaughtTarget);
    SetCopRule(7, 5, 6, 1, Always);
    SetCopRule(8, 6, 25, 1, IsHoldOver);
    SetCopRule(9, 26, 5, 1, HasCaughtTarget);
    SetCopRule(10, 24, 15, 1, IsFarFromTarget);
    SetCopRule(11, 15, 25, 1, Always);
}

// Resets the records and reads the settings of the opponents and the police cars.
// FUNCTION: SPEL 0x0040af90
void InitAiRecords()
{
    int i;
    for (i = 0; i < OPPONENT_COUNT; i++)
    {
        g_aiRecords[i].ResetCar();
        g_aiRecords[i].Reset(0);
        g_aiRecords[i].ResetWay(i);
        int speedTrigger;
        int laneTrigger;
        FindLastTriggers(g_aiRecords[i].m_object, &speedTrigger, &laneTrigger);
        HandleRacerTrigger(i, speedTrigger);
    }
    ReadRacerSettings();
    for (i = OPPONENT_COUNT; i < AI_RECORD_COUNT; i++)
    {
        g_aiRecords[i].m_object = -1;
        g_aiRecords[i].ResetCar();
        g_aiRecords[i].ResetWay(i);
    }
    ReadCopTactics();
    SetOpponentRules();
    SetCopRules();
    ClearWays();
}

// The opponent's record in g_aiRecords, or -1.
// FUNCTION: SPEL 0x0040b040
int FindOpponent(int object)
{
    int i;
    for (i = 0; g_aiRecords[i].m_object != object && i < g_opponentCount; i++)
        ;
    if (i == g_opponentCount)
        return -1;
    return i;
}
