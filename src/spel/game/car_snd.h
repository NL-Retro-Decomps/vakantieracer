// The sounds of the player's car. Defined in car_snd.cpp; the names are ours.
#ifndef CAR_SND_H
#define CAR_SND_H

#include "../davisupportlib/container.h"
#include "snd_main.h"

// How a sound changes between the lowest and the highest engine speed of a gear.
struct SoundRange
{
    int m_minimumPitch;
    int m_maximumPitch;
    int m_minimumVolume;
    int m_maximumVolume;
};

struct GearSound
{
    int m_source;                   // in g_sndEngine.m_sources, -1 without one
    Container<SoundRange> m_ranges; // for each gear
};

class EngineSound
{
public:
    EngineSound();
    ~EngineSound();
    void ReadRange(const char* section, const char* key, SoundRange* range);
    void Load(int car, const char* file);
    void ReadGearA(const char* section);
    void ReadGearB(const char* section);
    void ReadStationary(const char* section);
    void ReadCylinders(const char* section);
    void CreateMinimumRpm();
    int GetMinimumRpm(int gear);
    void SetMinimumRpm(int gear, int rpm);
    void FreeMinimumRpm();
    void ReadSettings(int car, const char* file);
    void Start();
    void Stop();
    void UpdateSound(int source, Container<SoundRange>& ranges, int rpm, int gear);
    void UpdateCylinders(int rpm, int gear);
    void PlayLoop(int source);
    void PlayLoops();
    void Update(int gear, int rpm, int speed);

    void PlayOnce(int source) { g_sndEngine.m_sources.Get(source)->Play(0); }

    int m_gearCount;
    int m_isStarted;
    int m_source; // the sounds are in g_sndEngine.m_sources, -1 without one
    int m_switchGearSource;
    int m_gear;
    int* m_minimumRpm; // for each gear, -1 when it is not known yet
    int m_maximumRpm;
    int m_minimumSpeed;
    int m_maximumSpeed;
    GearSound m_gearA; // what the A and B sounds are is not known
    GearSound m_gearB;
    int m_stationarySource;
    Container<SoundRange> m_stationary;
    Container<int> m_cylinderSources;
    Container<SoundRange> m_cylinders; // the pitch is the pause between two sounds, in ms
    float m_cylinderTime;               // when the last one was played
};

#endif
