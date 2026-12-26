// The game's 18 timers, in milliseconds. Original file: RED\Game\prog\gm_clock.cpp.
// Names are ours. docs/reference/race.md describes what each timer is for.
//
// FatalError gets the path and the line of the original source, so they are written out here.
#include <windows.h>

#include "../dxdraw/initlib.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\gm_clock.cpp"

const int TIMER_COUNT = 18;
const int NOT_STARTED = -1;

struct Timer
{
    int m_limit;
    int m_start; // the time it started, or NOT_STARTED
    int m_countsDown;
    int m_created;
    int m_pausedAt; // the time of the pause, or 0
};

// GLOBAL: SPEL 0x0054b768
Timer g_timers[TIMER_COUNT];

// FUNCTION: SPEL 0x00434be0
int CheckTimerIndex(int index)
{
    if (index < 0 || index >= TIMER_COUNT)
        FatalError("%s (%d) Incorrect timer index: %d", SOURCE, 64, index);
    return index;
}

// FUNCTION: SPEL 0x00434c10
void ResetTimer(int index)
{
    if (!g_timers[CheckTimerIndex(index)].m_created)
        FatalError("%s (%d) Timer not initted! index=%d", SOURCE, 86, index);

    int now = GetTickCount();
    g_timers[CheckTimerIndex(index)].m_start = now;
    g_timers[CheckTimerIndex(index)].m_pausedAt = 0;
}

// FUNCTION: SPEL 0x00434c80
void PauseTimer(int index)
{
    if (!g_timers[CheckTimerIndex(index)].m_created)
        FatalError("%s (%d) Timer not initted! index=%d", SOURCE, 111, index);

    if (!g_timers[CheckTimerIndex(index)].m_pausedAt)
    {
        int now = GetTickCount();
        g_timers[CheckTimerIndex(index)].m_pausedAt = now;
    }
}

// FUNCTION: SPEL 0x00434cf0
void ResumeTimer(int index)
{
    if (!g_timers[CheckTimerIndex(index)].m_created)
        FatalError("%s (%d) Timer not initted! index=%d", SOURCE, 141, index);

    if (g_timers[CheckTimerIndex(index)].m_pausedAt)
    {
        if (g_timers[CheckTimerIndex(index)].m_start == NOT_STARTED)
        {
            g_timers[CheckTimerIndex(index)].m_pausedAt = 0;
            return;
        }
        int paused = GetTickCount() - g_timers[CheckTimerIndex(index)].m_pausedAt;
        g_timers[CheckTimerIndex(index)].m_start += paused;
        g_timers[CheckTimerIndex(index)].m_pausedAt = 0;
    }
}

// The time that has passed, at most the limit; or the time that is left.
// FUNCTION: SPEL 0x00434dc0
int GetTimer(int index)
{
    if (!g_timers[CheckTimerIndex(index)].m_created)
        FatalError("%s (%d) Timer not initted! index=%d", SOURCE, 185, index);

    int now = GetTickCount();
    int paused;
    if (g_timers[CheckTimerIndex(index)].m_pausedAt)
        paused = now - g_timers[CheckTimerIndex(index)].m_pausedAt;
    else
        paused = 0;

    int elapsed;
    if (g_timers[CheckTimerIndex(index)].m_start == NOT_STARTED)
        elapsed = 0;
    else
        elapsed = now - g_timers[CheckTimerIndex(index)].m_start - paused;

    if (!g_timers[CheckTimerIndex(index)].m_countsDown)
    {
        if (elapsed >= g_timers[CheckTimerIndex(index)].m_limit)
            elapsed = g_timers[CheckTimerIndex(index)].m_limit;
        return elapsed;
    }

    int left = g_timers[CheckTimerIndex(index)].m_limit - elapsed;
    if (left < 0)
        left = 0;
    return left;
}

// A timer that was started starts again.
// FUNCTION: SPEL 0x00434ec0
void SetTimerLimit(int index, int limit)
{
    if (!g_timers[CheckTimerIndex(index)].m_created)
        FatalError("%s (%d) Timer not initted! index=%d", SOURCE, 251, index);
    if (limit < 0)
        FatalError("%s (%d) Illegal value for timer:%d msecs!", SOURCE, 257, limit);

    g_timers[CheckTimerIndex(index)].m_limit = limit;
    if (g_timers[CheckTimerIndex(index)].m_start != NOT_STARTED)
    {
        int now = GetTickCount();
        g_timers[CheckTimerIndex(index)].m_start = now;
    }
}

// FUNCTION: SPEL 0x00434f60
void CreateTimer(int index, int limit, int countsDown)
{
    if (limit < 0)
        FatalError("%s (%d) Illegal value for timer:%d msecs!", SOURCE, 287, limit);

    g_timers[CheckTimerIndex(index)].m_limit = limit;
    g_timers[CheckTimerIndex(index)].m_countsDown = countsDown;
    g_timers[CheckTimerIndex(index)].m_start = NOT_STARTED;
    g_timers[CheckTimerIndex(index)].m_pausedAt = 0;
    g_timers[CheckTimerIndex(index)].m_created = 1;
}

// FUNCTION: SPEL 0x00434ff0
int IsTimerExpired(int index)
{
    if (!g_timers[CheckTimerIndex(index)].m_created)
        FatalError("%s (%d) Timer not initted! index=%d", SOURCE, 320, index);

    if (g_timers[CheckTimerIndex(index)].m_start == NOT_STARTED)
        return 0;

    int now = GetTickCount();
    int paused;
    if (g_timers[CheckTimerIndex(index)].m_pausedAt)
        paused = now - g_timers[CheckTimerIndex(index)].m_pausedAt;
    else
        paused = 0;

    return now - g_timers[CheckTimerIndex(index)].m_start - paused >= g_timers[CheckTimerIndex(index)].m_limit;
}
