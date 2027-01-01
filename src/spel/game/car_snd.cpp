// The sounds of the player's car. Original file: RED\Game\prog\car_snd.cpp. The ones before
// 0x0041da80 lie between car_phys.cpp and it, so for these the file is a guess. The names are ours.
//
// ShowError and FatalError get the path and the line of the original source, so they are written
// out here. Some of the messages lack them although the text asks for them, as in the original.
#include <windows.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../dxdraw/inifile.h"
#include "../dxdraw/initlib.h"
#include "../dxdraw/sound.h"
#include "../engine/ifc_main.h"
#include "../engine/timing.h"
#include "car_snd.h"
#include "gm_config.h"
#include "snd_main.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\car_snd.cpp"

// SYNTHETIC: SPEL 0x0041e640
// $CRT_CPP_Initializer

// FUNCTION: SPEL 0x0041d7d0
EngineSound::EngineSound()
{
    m_gearCount = 0;
    m_isStarted = 0;
    m_source = -1;
    m_switchGearSource = -1;
    m_gear = -1;
    m_gearA.m_source = -1;
    m_gearB.m_source = -1;
    m_stationarySource = -1;
    m_minimumRpm = 0;
    float time = g_timing.GetUnk0x08();
    m_cylinderTime = time;
}

// FUNCTION: SPEL 0x0041d920
EngineSound::~EngineSound()
{
    Stop();
}

// FUNCTION: SPEL 0x0041da80
void EngineSound::ReadRange(const char* section, const char* key, SoundRange* range)
{
    char line[64];
    read_ini_string_setting(section, key, line, 63);
    ShowError(strlen(line) != 0, "%s(%d) Can't find car sound settings.\n Header: %s, Field: %s", SOURCE,
              86, section, key);
    int count = get_ini_arguments_online(line, 0);
    ShowError(count == 4,
              "%s (%d) Incorrect number of arguments found for car sound. Field: %sArgs=%d, Correct nr. of "
              "args:%d",
              SOURCE, 95, key, count, 4);
    range->m_minimumPitch = get_ini_argument_value(0);
    range->m_maximumPitch = get_ini_argument_value(1);
    range->m_minimumVolume = get_ini_argument_value(2);
    ShowError(range->m_minimumVolume >= 0 && range->m_minimumVolume <= 100,
              "%s (%d) Incorrect value for minimum volume!\nVolume:%d, header:%s", SOURCE, 103,
              range->m_minimumVolume, section);
    range->m_maximumVolume = get_ini_argument_value(3);
    ShowError(range->m_maximumVolume >= 0 && range->m_maximumVolume <= 100,
              "%s (%d) Incorrect value for maximum volume!\nVolume:%d, header:%s", SOURCE, 108,
              range->m_minimumVolume, section);
}

// FUNCTION: SPEL 0x0041db80
void EngineSound::Load(int car, const char* file)
{
    ReadSettings(car, file);
}

// FUNCTION: SPEL 0x0041dba0
void EngineSound::ReadGearA(const char* section)
{
    char name[64];
    read_ini_string_setting(section, "GearA", name, 63);
    ShowError(strlen(name) != 0, "%s (%d) No sound type name found for GearA sound.");
    m_gearA.m_source = g_sndEngine.m_sources.Add(name);
    CSndSource* source = g_sndEngine.m_sources.Get(m_gearA.m_source);
    source->m_sndBuffer = LoadSoundFile(source->m_type.m_filename.c_str(), 0);
    for (int i = 0; i < m_gearCount; i++)
    {
        char key[16];
        SoundRange range;
        wsprintf(key, "%s%d", "GearA", i);
        ReadRange(section, key, &range);
        m_gearA.m_ranges.Add(range);
    }
}

// FUNCTION: SPEL 0x0041dc80
void EngineSound::ReadGearB(const char* section)
{
    char name[64];
    read_ini_string_setting(section, "GearB", name, 63);
    ShowError(strlen(name) != 0, "%s (%d) No sound type name found for GearB sound.");
    m_gearB.m_source = g_sndEngine.m_sources.Add(name);
    CSndSource* source = g_sndEngine.m_sources.Get(m_gearB.m_source);
    source->m_sndBuffer = LoadSoundFile(source->m_type.m_filename.c_str(), 0);
    for (int i = 0; i < m_gearCount; i++)
    {
        char key[16];
        SoundRange range;
        wsprintf(key, "%s%d", "GearB", i);
        ReadRange(section, key, &range);
        m_gearB.m_ranges.Add(range);
    }
}

// FUNCTION: SPEL 0x0041dd60
void EngineSound::ReadStationary(const char* section)
{
    char name[64];
    read_ini_string_setting(section, "Stat", name, 63);
    ShowError(strlen(name) != 0, "%s (%d) No sound type name found for Stat sound.");
    m_stationarySource = g_sndEngine.m_sources.Add(name);
    CSndSource* source = g_sndEngine.m_sources.Get(m_stationarySource);
    source->m_sndBuffer = LoadSoundFile(source->m_type.m_filename.c_str(), 0);
    for (int i = 0; i < m_gearCount; i++)
    {
        char key[16];
        SoundRange range;
        wsprintf(key, "%s%d", "Stat", i);
        ReadRange(section, key, &range);
        m_stationary.Add(range);
    }
}

// FUNCTION: SPEL 0x0041de40
void EngineSound::ReadCylinders(const char* section)
{
    char line[128];
    read_ini_string_setting(section, "Cylinders", line, 127);
    if (strlen(line) == 0)
        return;
    int count = get_ini_arguments_online(line, 0);
    int i;
    for (i = 0; i < count; i++)
    {
        char name[128];
        get_ini_argument_string(i, name, 127);
        int index = g_sndEngine.m_sources.Add(name);
        CSndSource* source = g_sndEngine.m_sources.Get(index);
        source->m_sndBuffer = LoadSoundFile(source->m_type.m_filename.c_str(), 0);
        m_cylinderSources.Add(index);
    }
    if (count > 0)
    {
        for (i = 0; i < m_gearCount; i++)
        {
            char key[16];
            SoundRange range;
            wsprintf(key, "%s%d", "Cyl", i);
            ReadRange(section, key, &range);
            m_cylinders.Add(range);
        }
    }
}

// FUNCTION: SPEL 0x0041df70
void EngineSound::CreateMinimumRpm()
{
    if (m_minimumRpm)
        FatalError("%s (%d) Minimum RPM table already allocated!", SOURCE, 231);
    m_minimumRpm = new int[m_gearCount];
    if (!m_minimumRpm)
        FatalError("%s (%d) Could not allocate RPM table!", SOURCE, 236);
    for (int i = 0; i < m_gearCount; i++)
        m_minimumRpm[i] = -1;
}

// 0 when it is not known.
// FUNCTION: SPEL 0x0041dfe0
int EngineSound::GetMinimumRpm(int gear)
{
    int rpm = m_minimumRpm[gear];
    return rpm == -1 ? 0 : rpm;
}

// FUNCTION: SPEL 0x0041e000
void EngineSound::SetMinimumRpm(int gear, int rpm)
{
    if (m_minimumRpm[gear] == -1)
        m_minimumRpm[gear] = rpm;
}

// FUNCTION: SPEL 0x0041e020
void EngineSound::FreeMinimumRpm()
{
    if (m_minimumRpm)
        delete[] m_minimumRpm;
}

// FUNCTION: SPEL 0x0041e030
void EngineSound::ReadSettings(int car, const char* file)
{
    char section[32];
    char name[64];
    set_ini_filename(g_configFiles.Find(file)->c_str());
    sprintf(section, "%s%d", "Car", car);
    m_gearCount = read_ini_value_setting(section, "NrGears");
    ShowError(m_gearCount >= 0 && m_gearCount <= 6,
              "%s (%d) Incorrect value for nr of Gears!\nFilename:%s, Car:%d, NrGears: %d, header:%s", SOURCE,
              288, g_configFiles.Find(file)->c_str(), car, m_gearCount, section);
    CreateMinimumRpm();
    ReadGearA(section);
    ReadGearB(section);
    ReadStationary(section);
    ReadCylinders(section);

    read_ini_string_setting(section, "Start", name, 63);
    ShowError(strlen(name) != 0, "%s (%d) No sound type name found for start sound. Car=%d", car);
    m_source = g_sndEngine.m_sources.Add(name);

    read_ini_string_setting(section, "SwitchGear", name, 63);
    ShowError(strlen(name) != 0, "%s (%d) No sound type name found for switch gear sound. Car=%d", car);
    m_switchGearSource = g_sndEngine.m_sources.Add(name);
    CSndSource* source = g_sndEngine.m_sources.Get(m_switchGearSource);
    source->m_sndBuffer = LoadSoundFile(source->m_type.m_filename.c_str(), 0);

    SetMinimumRpm(0, read_ini_value_setting(section, "MinRpm"));
    m_maximumRpm = read_ini_value_setting(section, "MaxRpm");
    m_minimumSpeed = read_ini_value_setting(section, "MinSpeed");
    m_maximumSpeed = read_ini_value_setting(section, "MaxSpeed");
}

// FUNCTION: SPEL 0x0041e230
void EngineSound::Start()
{
    g_sndEngine.m_sources.Get(m_source)->Play(0);
    m_isStarted = 1;
}

// FUNCTION: SPEL 0x0041e260
void EngineSound::Stop()
{
    if (m_isStarted)
    {
        if (m_source != -1)
            g_sndEngine.m_sources.Get(m_source)->Stop();
        if (m_switchGearSource != -1)
            g_sndEngine.m_sources.Get(m_switchGearSource)->Stop();
        m_isStarted = 0;
    }
}

// FUNCTION: SPEL 0x0041e2b0
void EngineSound::UpdateSound(int source, Container<SoundRange>& ranges, int rpm, int gear)
{
    int minimum = GetMinimumRpm(gear);
    float ratio = (float)(rpm - minimum) / (m_maximumRpm - minimum);
    if (ratio < 0.0f)
        ratio = 0.0f;
    else if (ratio > 1.0f)
        ratio = 1.0f;
    int pitch = (int)((ranges[gear].m_maximumPitch - ranges[gear].m_minimumPitch) * ratio) +
                ranges[gear].m_minimumPitch;
    int volume = (int)((ranges[gear].m_maximumVolume - ranges[gear].m_minimumVolume) * ratio) +
                 ranges[gear].m_minimumVolume;
    ShowError(source != -1, "%s (%d), Sound source not initted!", SOURCE, 408);
    CSndSource* sound = g_sndEngine.m_sources.Get(source);
    sound->SetPitch(pitch);
    sound->SetVolume(volume);
}

// FUNCTION: SPEL 0x0041e3a0
void EngineSound::UpdateCylinders(int rpm, int gear)
{
    int count = m_cylinderSources.Count();
    if (count == 0)
        return;
    int minimum = GetMinimumRpm(gear);
    float ratio = (float)(rpm - minimum) / (m_maximumRpm - minimum);
    if (ratio < 0.0f)
        ratio = 0.0f;
    else if (ratio > 1.0f)
        ratio = 1.0f;
    rand();
    int pause = (int)((m_cylinders[gear].m_maximumPitch - m_cylinders[gear].m_minimumPitch) * ratio) +
                m_cylinders[gear].m_minimumPitch;
    float seconds = pause * 0.001f;
    if (g_timing.GetUnk0x08() - m_cylinderTime >= seconds)
    {
        int volume =
            (int)((m_cylinders[gear].m_maximumVolume - m_cylinders[gear].m_minimumVolume) * ratio) +
            m_cylinders[gear].m_minimumVolume;
        int index = rand() % count;
        int source = m_cylinderSources[index];
        CSndSource* sound = g_sndEngine.m_sources.Get(source);
        sound->Play(0);
        sound->SetVolume(volume);
        m_cylinderTime = g_timing.GetUnk0x08();
    }
}

// FUNCTION: SPEL 0x0041e4e0
void EngineSound::PlayLoop(int source)
{
    if (source == -1)
        FatalError("%s (%d) Sound not initialised!", SOURCE, 464);
    g_sndEngine.m_sources.Get(source)->Play(1);
}

// FUNCTION: SPEL 0x0041e520
void EngineSound::PlayLoops()
{
    PlayLoop(m_gearA.m_source);
    PlayLoop(m_gearB.m_source);
    PlayLoop(m_stationarySource);
}

// FUNCTION: SPEL 0x0041e550
void EngineSound::Update(int gear, int rpm, int speed)
{
    if (!m_isStarted)
        return;
    if (g_sndEngine.m_sources.Get(m_source)->IsPlaying())
        return;
    ShowError(gear >= 0 && gear < m_gearCount,
              "%s (%d) Invalid gear given.\nNr. of gears: %d, gear: %d", SOURCE, 495, m_gearCount, gear);
    if (m_gear == -1)
        PlayLoops();
    if (gear != m_gear)
    {
        if (m_gear >= 0 && m_gear < m_gearCount)
            PlayOnce(m_switchGearSource);
        SetMinimumRpm(gear, rpm);
    }
    UpdateSound(m_gearA.m_source, m_gearA.m_ranges, rpm, gear);
    UpdateSound(m_gearB.m_source, m_gearB.m_ranges, rpm, gear);
    UpdateSound(m_stationarySource, m_stationary, rpm, gear);
    UpdateCylinders(rpm, gear);
    m_gear = gear;
}

// VTABLE: SPEL 0x004e051c
// class Container<int>

// VTABLE: SPEL 0x004e052c
// class Container<SoundRange>

// Template code for the ranges and the cylinders.
// TEMPLATE: SPEL 0x0041e670
// ??1?$Container@USoundRange@@@@QAE@XZ

// TEMPLATE: SPEL 0x0041e6b0
// ?Count@?$Container@USoundRange@@@@UAEHXZ

// TEMPLATE: SPEL 0x0041e6d0
// ?Last@?$Container@USoundRange@@@@UAEAAUSoundRange@@XZ

// TEMPLATE: SPEL 0x0041e6f0
// ?Clear@?$Container@USoundRange@@@@UAEXXZ

// TEMPLATE: SPEL 0x0041e750
// ??1?$Container@H@@QAE@XZ

// TEMPLATE: SPEL 0x0041e790
// ??1?$vector@USoundRange@@V?$allocator@USoundRange@@@std@@@std@@QAE@XZ

// TEMPLATE: SPEL 0x0041e7c0
// ?insert@?$vector@USoundRange@@V?$allocator@USoundRange@@@std@@@std@@QAEXPAUSoundRange@@IABU3@@Z
