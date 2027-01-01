// Timing. Original file: RED\Engine\prog\tmg_main.cpp. The names are ours, except the ones in the
// messages. Start lies between Ifc_main.cpp and this file, so for that one the file is a guess.
#include <string> // the original has its start-up function here (0x004778c0)
#include <windows.h>

#include "../dxdraw/initlib.h"
#include "../t_array.h"
#include "timing.h"

#define SOURCE "D:\\Work\\RED\\Engine\\prog\\tmg_main.cpp"

const int ELAPSED_COUNT = 4;

inline Timing::Timing()
{
    m_elapsed = 0;
    m_time = 0;
}

inline Timing::~Timing()
{
}

// GLOBAL: SPEL 0x00565a88
Timing g_timing;

// The times of the last frames, before they are averaged.
// GLOBAL: SPEL 0x00565a40
// g_elapsedBuffer
T_ARRAY<float> g_elapsedBuffer("g_elapsed_buffer", "float", ELAPSED_COUNT);

// The place in the buffer for the next time.
// GLOBAL: SPEL 0x00565a98
int g_elapsedIndex = 0;

inline void ClearElapsed()
{
    for (int i = 0; i < ELAPSED_COUNT; i++)
        g_elapsedBuffer.m_items[i] = 0.1f;
}

// Without a precise counter it counts in milliseconds.
// FUNCTION: SPEL 0x004775d0
void Timing::Start()
{
    LARGE_INTEGER frequency;
    m_hasCounter = QueryPerformanceFrequency(&frequency);
    if (m_hasCounter)
        m_frequency = (float)frequency.QuadPart;
    else
        m_frequency = 1000.0f;
    g_elapsedBuffer.AllocateUsed(ELAPSED_COUNT);
    ClearElapsed();
    Update();
}

// Half of the time of a frame counts, with a quarter and two eighths of the three before it.
// FUNCTION: SPEL 0x004776f0
void Timing::Update()
{
    LARGE_INTEGER counter;
    if (m_hasCounter)
    {
        if (QueryPerformanceCounter(&counter))
        {
            float time = (float)counter.QuadPart / m_frequency;
            m_elapsed = time - m_time;
            m_time = time;
        }
        else
            FatalError("%s(%d) - %s() -\nHiRes timer failure.\n", SOURCE, 102, "UpdateTimes");
    }
    else
    {
        float time = (float)timeGetTime() / m_frequency;
        m_elapsed = time - m_time;
        m_time = time;
    }
    float weight = 0.5f;
    g_elapsedBuffer.m_items[g_elapsedIndex] = m_elapsed;
    m_elapsed *= weight;
    int index = g_elapsedIndex;
    for (int i = 0; i < 2; i++)
    {
        index--;
        if (index < 0)
            index = ELAPSED_COUNT - 1;
        weight *= 0.5f;
        m_elapsed += weight * g_elapsedBuffer.m_items[index];
    }
    index--;
    if (index < 0)
        index = ELAPSED_COUNT - 1;
    m_elapsed += weight * g_elapsedBuffer.m_items[index];
    g_elapsedIndex++;
    if (g_elapsedIndex >= ELAPSED_COUNT)
        g_elapsedIndex = 0;
}

// FUNCTION: SPEL 0x004777e0
float Timing::GetUnk0x08()
{
    return m_time;
}

// Zero and everything above 0.1 second count as 0.1.
// FUNCTION: SPEL 0x004777f0
float Timing::GetUnk0x0c()
{
    if (m_elapsed == 0.0f)
        return 0.1f;
    if (m_elapsed > 0.1)
        return 0.1f;
    return m_elapsed;
}

// FUNCTION: SPEL 0x00477830
void Timing::Reset()
{
    LARGE_INTEGER counter;
    if (m_hasCounter)
    {
        if (QueryPerformanceCounter(&counter))
        {
            float time = (float)counter.QuadPart / m_frequency;
            m_elapsed = time - m_time;
            m_time = time;
        }
        else
            FatalError("%s(%d) - %s() -\nHiRes timer failure.\n", SOURCE, 209, "reset");
    }
    else
    {
        float time = (float)timeGetTime() / m_frequency;
        m_elapsed = time - m_time;
        m_time = time;
    }
    ClearElapsed();
    m_elapsed = 0.0f;
}

// SYNTHETIC: SPEL 0x004778c0
// $CRT_CPP_Initializer
