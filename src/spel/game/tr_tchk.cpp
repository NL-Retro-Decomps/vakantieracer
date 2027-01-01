// The time checks. Original file: RED\Game\prog\tr_tchk.cpp. The names are ours.
//
// FatalError gets the path and the line of the original source, so they are written out here.
#include <string> // the original has its start-up function here (0x00441730)

#include "../dxdraw/initlib.h"
#include "events.h"
#include "gm_clock.h"
#include "plr_car.h"
#include "settings.h"
#include "triggers.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\tr_tchk.cpp"

// The times of the time checks in this lap, and in the fastest one.
// GLOBAL: SPEL 0x0054e314
int g_timeChecks[MAX_TIME_CHECKS] = {0};

// GLOBAL: SPEL 0x0054e33c
int g_recordTimeChecks[MAX_TIME_CHECKS] = {0};

// The chunks of the checkpoints that the player passed.
// GLOBAL: SPEL 0x0054e364
int g_checkpointChunks[32] = {0};

// GLOBAL: SPEL 0x0054e3e4
int g_lapTimeDifference = 0;

// GLOBAL: SPEL 0x0054e3e8
int g_timeCheckCount = 0;

// GLOBAL: SPEL 0x0054e3ec
int g_isCheckpointPassed = 0;

// GLOBAL: SPEL 0x0054e3f0
int g_timeLeft = 0;

// GLOBAL: SPEL 0x0054e3f4
int g_checkpointCount = 0;

// The difference with the same time check in the fastest lap.
// FUNCTION: SPEL 0x004415d0
void CheckLapTime(int)
{
    int time = GetTimer(0);
    if (g_lapRecord == 0x0fffffff)
    {
        g_lapTimeDifference = 0;
        g_timeChecks[g_timeCheckCount] = time;
        g_timeCheckCount++;
        return;
    }
    if (g_timeCheckCount < 0 || g_timeCheckCount >= MAX_TIME_CHECKS)
        FatalError("%s (%d) Index current time check incorrect!\nIndex: %d", SOURCE, 68, g_timeCheckCount);
    g_lapTimeDifference = time - g_recordTimeChecks[g_timeCheckCount];
    g_timeChecks[g_timeCheckCount] = time;
    g_timeCheckCount++;
}

// FUNCTION: SPEL 0x00441650
void AddExtraTime(int)
{
    int time = GetTimer(11);
    SetTimerLimit(11, g_timeLeft + time);
    PlaySample("CHECKPOINT", 0);
}

// Remembers the player's chunk as a checkpoint, unless one next to it is there already.
// FUNCTION: SPEL 0x00441680
int AddCheckpoint()
{
    for (int i = 0; i < g_checkpointCount; i++)
        if (g_playerChunk >= g_checkpointChunks[i] - 1 && g_playerChunk <= g_checkpointChunks[i] + 1)
            return 0;
    g_checkpointChunks[g_checkpointCount] = g_playerChunk;
    g_checkpointCount++;
    return 1;
}

// Trigger 45.
// FUNCTION: SPEL 0x004416d0
void TriggerCheckpoint(int object)
{
    if (g_hasCheckpoints && AddCheckpoint())
    {
        if (!g_stages[g_stage].m_isCity)
            AddExtraTime(object);
        else
            CheckLapTime(object);
        g_message = 44;
        g_isCheckpointPassed = 1;
    }
}

// SYNTHETIC: SPEL 0x00441730
// $CRT_CPP_Initializer
