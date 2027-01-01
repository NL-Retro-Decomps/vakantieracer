// The sounds of the race. Original file: RED\Game\prog\snd_main.cpp. The names are ours.
#include "snd_main.h"

#include <string.h>

#include "../dxdraw/initlib.h"
#include "../dxdraw/hwinfo.h"
#include "../engine/camera.h"
#include "../engine/object.h"
#include "../engine/math3d.h"
#include "cm_main.h"
#include "events.h"
#include "gm_body.h"
#include "gm_config.h"
#include "plr_car.h"
#include "settings.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\snd_main.cpp"

const int MUSIC_MEMORY = 17000000;

struct SampleName
{
    char m_name[0x40];
    int m_source;
};

// GLOBAL: SPEL 0x0054d0b8
CSndEngine g_sndEngine;

// GLOBAL: SPEL 0x0054d32c
int g_sampleCount = 0;

// GLOBAL: SPEL 0x0054d330
SampleName* g_sampleNames = 0;

// FUNCTION: SPEL 0x0043c7a0
void InitSound()
{
    if (!g_sndEngine.Init(2000, 300, GetSoundBuffers(), GetSound() == 0))
    {
        Log("Warning: Could not init SndEngine (sound card busy?) -> disabling all sound.");
        skelet2d_set_sound(0);
    }
    g_configFiles.Register("SOUND.INI", "Sound Settings");
    g_sndEngine.ReadIni(g_configFiles.Find("Sound Settings")->c_str());

    int count = g_sndEngine.m_types.m_count;
    g_sampleCount = count;
    if (count)
    {
        g_sampleNames = new SampleName[count];
        if (!g_sampleNames)
            FatalError("%s (%d) Couldn't allocate static sound sources!Number trying to allocate: %d", SOURCE, 74,
                       count);
        for (int i = 0; i < count; i++)
        {
            CSndType& type = g_sndEngine.m_types.Get(i);
            if (type.m_name.length() >= sizeof(g_sampleNames[i].m_name))
                FatalError("%s (%d) Sound type name too long! Type: %d", SOURCE, 85, i);
            strcpy(g_sampleNames[i].m_name, type.m_name.c_str());
            g_sampleNames[i].m_source = g_sndEngine.m_sources.Add(i);
        }
    }
    StartMusic();
}

// FUNCTION: SPEL 0x0043c900
void ExitSound()
{
    StopMusic();
    if (g_sampleNames)
        delete[] g_sampleNames;
    g_sndEngine.Exit();
}

// FUNCTION: SPEL 0x0043c930
void SetSoundVolume()
{
    int groups = g_sndEngine.ParseGroups("MUSIC|COPS");
    g_sndEngine.SetGroupVolume(~groups, GetSfxVolumeSetting());
}

// FUNCTION: SPEL 0x0043c960
void SetMusicVolume()
{
    int group = g_sndEngine.GetGroup("MUSIC");
    g_sndEngine.SetGroupVolume(group, GetMusicVolumeSetting());
}

// The copies of the arguments are needed for the match.
// FUNCTION: SPEL 0x0043c990
int IsSameName(const char* a, const char* b)
{
    const char* first = a;
    const char* second = b;
    while (*first == *second)
    {
        if (!*first)
            return 1;
        first++;
        second++;
    }
    return 0;
}

// FUNCTION: SPEL 0x0043c9c0
int FindSample(const char* name)
{
    for (int i = 0; i < g_sampleCount; i++)
        if (IsSameName(name, g_sampleNames[i].m_name))
            return i;
    return -1;
}

// FUNCTION: SPEL 0x0043ca10
void PlaySample(const char* name, int loop)
{
    if (GetSound())
    {
        int sample = FindSample(name);
        if (sample == -1)
            FatalError("%s (%d) Static sample %s not found!", SOURCE, 227, name);
        g_sndEngine.m_sources.Get(sample)->Play(loop);
    }
}

// FUNCTION: SPEL 0x0043ca70
void UpdateListener()
{
    if (GetSound())
    {
        D3DMATRIX matrix = g_cameras[g_raceCameras.m_numbers[g_cameraKind]].m_matrix;
        matrix._31 = -matrix._31;
        matrix._32 = -matrix._32;
        matrix._33 = -matrix._33;
        Vector3 speed = g_objects[g_playerObject].GetVelocity();
        int angle = (int)g_objectTypes[g_objects[g_playerObject].m_type].m_angle;
        Vector3 velocity;
        velocity.x = Cosine(angle) * speed.x - Sine(angle) * speed.z;
        velocity.z = Sine(angle) * speed.x + Cosine(angle) * speed.z;
        velocity.y = 0.0f;
        matrix._41 *= 0.1f;
        matrix._42 *= 0.1f;
        matrix._43 *= 0.1f;
        g_sndEngine.SetListener(&matrix, &velocity);
    }
}

// FUNCTION: SPEL 0x0043cba0
void SetObjectSound(int object, const char* name)
{
    if (name)
        g_objects[object].m_sample = g_sndEngine.m_sources.Add(name);
}

// FUNCTION: SPEL 0x0043cbd0
void PlayObjectSound(int object, int loop)
{
    if (GetSound())
    {
        Vector3 speed = g_objects[object].GetVelocity();
        ObjectType& type = g_objectTypes[g_objects[object].m_type];
        int angle = (int)type.m_angle;
        Vector3 velocity;
        velocity.x = Cosine(angle) * speed.x - Sine(angle) * speed.z;
        velocity.y = 0.0f;
        velocity.z = Sine(angle) * speed.x + Cosine(angle) * speed.z;
        Vector3 position;
        position.x = type.m_position.x * 0.1f;
        position.y = type.m_position.y * 0.1f;
        position.z = type.m_position.z * 0.1f;
        Log("Handling sound source object %d\n", object);
        int source = g_objects[object].m_sample;
        CSndSource* sound = g_sndEngine.m_sources.Get(source);
        sound->Update(position, velocity, loop);
    }
}

// Lets the sound come from the object.
// FUNCTION: SPEL 0x0043cd10
void PlaySoundAtObject(int object, int source, int loop)
{
    if (GetSound())
    {
        Vector3 speed = g_objects[object].GetVelocity();
        ObjectType& type = g_objectTypes[g_objects[object].m_type];
        int angle = (int)type.m_angle;
        Vector3 velocity;
        velocity.x = Cosine(angle) * speed.x - Sine(angle) * speed.z;
        velocity.y = 0.0f;
        velocity.z = Sine(angle) * speed.x + Cosine(angle) * speed.z;
        Vector3 position;
        position.x = type.m_position.x * 0.1f;
        position.y = type.m_position.y * 0.1f;
        position.z = type.m_position.z * 0.1f;
        Log("Handling sound source object %d\n", object);
        CSndSource* sound = g_sndEngine.m_sources.Get(source);
        sound->Update(position, velocity, loop);
    }
}

// FUNCTION: SPEL 0x0043ce40
void StartMusic()
{
    if (g_music < 0 || g_music >= g_musicCount)
        FatalError("%s (%d) Illegal index music (%d of %d)!", SOURCE, 381, g_music, g_musicCount);
    if (GetMusicVolumeSetting() > 0)
    {
        if (g_totalMemory > MUSIC_MEMORY)
        {
            PlaySample(g_musicNames[g_music], 1);
            SetMusicVolume();
        }
        else
        {
            SetMusicVolumeSetting(0);
            Log("%d total memory: %d needed for music -> disabling music\n", g_totalMemory, MUSIC_MEMORY);
        }
    }
}

// FUNCTION: SPEL 0x0043ced0
void StopMusic()
{
    if (GetMusicVolumeSetting())
    {
        int sample = FindSample(g_musicNames[g_music]);
        if (sample == -1)
            FatalError("%s (%d) Static sound source for music not found!\nName:%s", SOURCE, 414, g_musicNames[g_music]);
        g_sndEngine.m_sources.Get(sample)->Stop();
    }
}

// SYNTHETIC: SPEL 0x0043cf40
// $CRT_CPP_Initializer
