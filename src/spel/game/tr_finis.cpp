// The laps and the finish. Original file: RED\Game\prog\Tr_finis.cpp. The names are ours, except
// trigger_find_start_position. docs/reference/race.md describes what happens at the finish.
//
// FatalError gets the path and the line of the original source, so they are written out here.
#include "../dxdraw/initlib.h"
#include "../engine/ifc_main.h"
#include "../engine/object.h"
#include "../engine/rd_main.h"
#include "../engine/waypoint.h"
#include "ai.h"
#include "events.h"
#include "gm_clock.h"
#include "plr_car.h"
#include "plr_main.h"
#include "settings.h"
#include "triggers.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\Tr_finis.cpp"

// GLOBAL: SPEL 0x0054d348
int g_lapTimes[MAX_LAP_TIMES] = {0};

// GLOBAL: SPEL 0x0054e2e4
int g_isFinishValid = 0;

// The number of time checks in the last lap.
// GLOBAL: SPEL 0x004feee0
int g_lastTimeCheckCount = -1;

// FUNCTION: SPEL 0x00440500
void CompleteLap()
{
    int time = GetTimer(0);
    g_lastLapTime = time;
    if (g_lap >= 0 && g_lap < MAX_LAP_TIMES)
        g_lapTimes[g_lap] = time;
    g_lap++;
    if (g_lap > g_lapCount)
        g_lap = g_lapCount;
    if (g_lap < 0)
        g_lap = 0;
    if (time < g_lapRecord)
    {
        g_lapRecord = time;
        if (g_timeCheckCount < 0 || g_timeCheckCount >= MAX_TIME_CHECKS)
            FatalError("%s (%d) Incorrect nr of time checks! Time checks: %d", SOURCE, 75, g_timeCheckCount);
        for (int i = 0; i < g_timeCheckCount; i++)
            g_recordTimeChecks[i] = g_timeChecks[i];
    }
    else if (g_lap == g_lapCount - 1)
        g_message = 45;
    g_lastTimeCheckCount = g_timeCheckCount;
    g_timeCheckCount = 0;
    ResetTimer(0);
}

// FUNCTION: SPEL 0x004405d0
void SaveRaceRecord()
{
    StopRaceTimer();
    if (g_raceTime < g_raceRecord)
        g_raceRecord = g_raceTime;
}

// Trigger 14. This one and the next two lie between Tr_finis.cpp and tr_tchk.cpp, so the file is a
// guess.
// FUNCTION: SPEL 0x004405f0
void TriggerFinish(int object)
{
    if (g_gameState != 0 && g_gameState != 7 && g_gameState != 8)
        return;
    if (!g_isFinishValid)
        return;
    if (g_objects[object].m_chunk > g_objects[object].m_previousChunk)
    {
        CompleteLap();
        if (g_lap >= g_lapCount)
        {
            Log("car is finished\n");
            SaveRaceRecord();
            SetGameState(3);
            g_timeLeft = GetTimer(11);
            g_objects[g_playerObject].m_isVisible = 1;
            g_isFinished = 1;
            if (g_playerPosition > g_opponentCount)
                g_playerPosition = g_opponentCount;
        }
    }
    else
    {
        Log("car is trying to finish illegal\n");
        g_isFinishValid = 0;
    }
}

// Trigger 15.
// FUNCTION: SPEL 0x004406c0
void TriggerFinishValid(int)
{
    g_isFinishValid = 1;
}

// The place of the finish in the track.
// FUNCTION: SPEL 0x004406d0
int trigger_find_start_position()
{
    int count = g_chunkOrderCount;
    for (int i = 0; i < count; i++)
    {
        Chunk* chunk = &g_chunks[g_chunkOrder[i]];
        if (chunk->m_triggers[0] == 14 || chunk->m_triggers[1] == 14)
            return WrapChunk(i);
    }
    FatalError("(trigger_find_start_position) unable to find finish trigger in map");
    return 0;
}

// SYNTHETIC: SPEL 0x00440740
// $CRT_CPP_Initializer
