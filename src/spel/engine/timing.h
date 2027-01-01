// Timing. Defined in tmg_main.cpp; the names are ours.
#ifndef TIMING_H
#define TIMING_H

class Timing
{
public:
    Timing();
    ~Timing();

    void Start();
    void Update();
    float GetTime();    // the time of the last update, in seconds
    float GetElapsed(); // the time of a frame, in seconds
    void Reset();

    int m_hasCounter;
    float m_frequency;
    float m_time;
    float m_elapsed;
};

extern Timing g_timing; // 0x00565a88

#endif
