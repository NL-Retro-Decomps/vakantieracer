// The records of the opponents and the police cars. Original file: RED\Game\prog\ai_fsm.cpp.
// The functions before 0x004066b0 come after its start-up functions, so they belong to it too. The
// names are ours.
//
// FatalError gets the path and the line of the original source, so they are written out here.
#include <iostream>

// GLOBAL: SPEL 0x00514029
// _Ios_init

// GLOBAL: SPEL 0x00514028
// _Wios_init

#include <stdlib.h>
#include <string>

#include "../dxdraw/initlib.h"
#include "../engine/object.h"
#include "../engine/timing.h"
#include "ai.h"
#include "ai_radio.h"
#include "plr_car.h"
#include "settings.h"
#include "snd_main.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\ai_fsm.cpp"

const int AI_RULE_COUNT = 25;

extern int g_activeCops[ACTIVE_COP_COUNT]; // 0x00516d9c

int GetCopType(int object);         // 0x00403910
TacticStep* PickTactic(int object); // 0x00403950
void ApplyRules(int record);
void UpdateSiren();                 // 0x00414e00

// GLOBAL: SPEL 0x00514030
AiRule g_opponentRules[AI_RULE_COUNT];

// GLOBAL: SPEL 0x00513e98
AiRule g_copRules[AI_RULE_COUNT];

// GLOBAL: SPEL 0x005141c0
AiRecord g_aiRecords[AI_RECORD_COUNT];

// FUNCTION: SPEL 0x00405fe0
AiRule::AiRule()
{
    m_from = -1;
    m_to = -1;
    m_value = 0;
}

// FUNCTION: SPEL 0x00406000
void AiRecord::Reset(int state)
{
    m_state = state;
    m_target = -1;
    m_timer = 0;
    m_stateTime = -10.0f;
    m_lapCount = 0;
    m_unk0x48 = 0;
    m_path = -1;
    m_lanePreference = 0;
    m_chunk = -1;
    m_paceMode = 0;
    m_timeSinceChase = 1.0f;
    m_damage = 0;
    for (int i = 0; i < 10; i++)
        m_targetPositions[i] = -1;
}

// Applies the rules to every record, and updates the siren once when a police car is among them.
// FUNCTION: SPEL 0x00406050
void UpdateAiRecords()
{
    int isSirenUpdated = 0;
    for (int i = 0; i < AI_RECORD_COUNT; i++)
        if (g_aiRecords[i].m_object != -1)
        {
            ApplyRules(i);
            if (i >= OPPONENT_COUNT && !isSirenUpdated)
            {
                if (g_textureCopy)
                    UpdateSiren();
                isSirenUpdated = 1;
            }
        }
}

// Applies the first rule that fits the record: it goes to another state. Stops the sound of the car in the
// states 9 and 25 of a police car, and starts it in the others. The second look at m_from is needed for the
// match.
// FUNCTION: SPEL 0x004060a0
void ApplyRules(int record)
{
    int i = 0;
    AiRule* rules;
    int object = g_aiRecords[record].m_object;
    if (record < g_opponentCount)
        PlayObjectSound(object, 1);
    else if (g_aiRecords[record].m_state != 9 && g_aiRecords[record].m_state != 25)
        PlayObjectSound(object, 1);
    else
    {
        int sample = g_objects[object].m_sample;
        g_sndEngine.m_sources.Get(sample)->Stop();
    }
    if (record < OPPONENT_COUNT)
    {
        rules = g_opponentRules;
        g_aiRecords[record].m_timeSinceChase += g_timing.GetElapsed();
    }
    else
    {
        rules = g_copRules;
        if (g_textureCopy)
            UpdateSiren();
    }
    while (rules[i].m_from != g_aiRecords[record].m_state ||
           (rules[i].m_from == g_aiRecords[record].m_state && rules[i].m_value != rules[i].m_condition(record)))
    {
        i++;
        if (i >= AI_RULE_COUNT)
            return;
    }
    g_aiRecords[record].m_state = rules[i].m_to;
}

// Returns 0 when the table has no such rule.
// FUNCTION: SPEL 0x00406190
int SetOpponentRule(int index, int from, int to, int value, int (*condition)(int record))
{
    if (index >= AI_RULE_COUNT)
        return 0;
    g_opponentRules[index].m_from = from;
    g_opponentRules[index].m_to = to;
    g_opponentRules[index].m_value = value;
    g_opponentRules[index].m_condition = condition;
    return 1;
}

// FUNCTION: SPEL 0x004061d0
int SetCopRule(int index, int from, int to, int value, int (*condition)(int record))
{
    if (index >= AI_RULE_COUNT)
        return 0;
    g_copRules[index].m_from = from;
    g_copRules[index].m_to = to;
    g_copRules[index].m_value = value;
    g_copRules[index].m_condition = condition;
    return 1;
}

// Gives a police car at a road block a record.
// FUNCTION: SPEL 0x00406210
void AddRoadBlockCop(int object, int target)
{
    for (int i = 0; i < AI_RECORD_COUNT; i++)
        if (g_aiRecords[i].m_object == -1)
        {
            g_aiRecords[i].m_object = object;
            g_aiRecords[i].m_target = target;
            g_aiRecords[i].m_state = 26;
            g_objects[object].m_frameHandler = UpdateCop;
            g_objects[object].m_isOnTrack = 0;
            return;
        }
    Log("Could not place roadblock cop %d with target object %d\n", object, target);
}

inline bool IsFree(int record)
{
    return g_aiRecords[record].m_object == -1;
}

inline bool IsChasing(int record, int target)
{
    return g_aiRecords[record].m_target == target && g_aiRecords[record].m_state != 25;
}

// The time since the last chase of an opponent, or of the player when racer is -1. It counts from 1.
inline float GetTimeSinceChase(int racer)
{
    if (racer == -1)
        return g_timeSinceChase;
    return g_aiRecords[racer].m_timeSinceChase;
}

inline void SetTimeSinceChase(int racer, float value)
{
    if (racer == -1)
        g_timeSinceChase = value;
    else
        g_aiRecords[racer].m_timeSinceChase = value;
}

// Lets a police car chase the player or an opponent, when a record is free and not too many police cars do so
// already. On a circuit the chance gets smaller with the time since the last chase. Returns 0 when there is no
// chase, after a look past the end of the table when no record is free. The string is not used.
// FUNCTION: SPEL 0x004062a0
int StartChase(int cop, int target)
{
    int i = OPPONENT_COUNT;
    std::string unused;
    if (!g_hasPolice)
        return 0;
    if (GetCopType(cop) == 2 && g_league != 2)
        return 0;
    int maximum;
    if (target == g_playerObject)
    {
        if (g_difficulty == 0)
            maximum = g_copsPerPlayerEasy;
        else
            maximum = g_copsPerPlayerHard;
    }
    else
        maximum = g_copsPerRacer;
    int racer = FindAiRecord(target);
    if (g_stages[g_stage].m_isCity == 1)
    {
        float time = GetTimeSinceChase(racer);
        float limit = g_timing.GetElapsed() * 5000.0f;
        if (rand() % (int)time * 200 > limit)
            return 0;
    }
    for (; i < AI_RECORD_COUNT; i++)
    {
        if (IsFree(i))
            break;
    }
    if (IsFree(i))
    {
        int record = i;
        int count = 0;
        for (i = OPPONENT_COUNT; i < AI_RECORD_COUNT; i++)
        {
            if (IsChasing(i, target))
                count++;
        }
        if (count < maximum)
        {
            g_aiRecords[record].m_object = cop;
            g_aiRecords[record].m_state = 24;
            g_aiRecords[record].m_target = target;
            g_aiRecords[record].m_skill = 19.0f;
            if (target == g_playerObject)
                g_copRadio.Say(1, g_playerObject);
            SetTimeSinceChase(racer, 1.0f);
            g_objects[cop].m_flags |= 3;
            g_objects[cop].m_isOpposite = g_objects[g_playerObject].m_isOpposite;
            SetSiren(cop, 1);
            if (FindTraffic(cop) >= 0)
                g_trafficCars[FindTraffic(cop)].m_flags |= 0x4000;
            g_objects[cop].m_frameHandler = UpdateCop;
            g_objects[cop].m_isOnTrack = 0;
            g_objects[cop].m_handler = DropOnGround;
            g_aiRecords[record].m_tactic = PickTactic(cop);
            g_aiRecords[record].m_step = 0;
            g_aiRecords[record].m_stepTime = 0.0f;
            g_aiRecords[record].m_car = 6 + GetCopType(cop);
            g_aiRecords[record].m_stateTime = -3.0f;
            return 1;
        }
        return 0;
    }
    return 0;
}

// Gives a police car that waits for the player a record. Returns 0 when there is none left, after a
// look past the end of the table.
// FUNCTION: SPEL 0x00406600
int AddWaitingCop(int object, int path)
{
    int i;
    for (i = OPPONENT_COUNT; i < AI_RECORD_COUNT; i++)
        if (g_aiRecords[i].m_object == -1)
            break;
    if (g_aiRecords[i].m_object == -1)
    {
        g_aiRecords[i].m_object = object;
        g_aiRecords[i].m_state = 19;
        g_aiRecords[i].m_target = g_playerObject;
        g_aiRecords[i].m_car = 6;
        g_aiRecords[i].m_path = path;
        g_aiRecords[i].m_waypoint = 0;
        g_objects[object].m_flags |= 3;
        g_objects[object].m_handler = DropOnGround;
        return 1;
    }
    return 0;
}

// Takes a police car out of the game.
// FUNCTION: SPEL 0x004066b0
void FreeAiRecord(int record)
{
    if (record < OPPONENT_COUNT)
    {
        FatalError("Illegal cop, this is a racer: %s %d", SOURCE, 605);
        return;
    }
    for (int i = 0; i < ACTIVE_COP_COUNT; i++)
        if (g_activeCops[i] == g_aiRecords[record].m_object)
        {
            g_activeCops[i] = -1;
            i = ACTIVE_COP_COUNT;
        }
    g_aiRecords[record].m_object = -1;
    g_aiRecords[record].Reset(-1);
}

// The record of an object, or -1.
// FUNCTION: SPEL 0x00406720
int FindAiRecord(int object)
{
    int i;
    for (i = 0; i < AI_RECORD_COUNT; i++)
        if (g_aiRecords[i].m_object == object)
            break;
    if (i == AI_RECORD_COUNT)
        return -1;
    return i;
}

// Whether a car with a record follows the path. The start-up functions of the next file,
// ai_main.CPP, begin right after it.
// FUNCTION: SPEL 0x00406750
int IsPathInUse(int path)
{
    for (int i = 0; i < AI_RECORD_COUNT; i++)
        if (g_aiRecords[i].m_path == path && g_aiRecords[i].m_object != -1)
            return 1;
    return 0;
}

// SYNTHETIC: SPEL 0x00406780
// $CRT_CPP_Initializer
