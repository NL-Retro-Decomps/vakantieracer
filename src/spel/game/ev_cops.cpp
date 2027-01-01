// The arrest of the player. Original file: RED\Game\prog\ev_cops.cpp. The names are ours, except
// g_times_caught, which is in a message.
#include <iostream>

// GLOBAL: SPEL 0x00519ce9
// _Ios_init

// GLOBAL: SPEL 0x00519ce8
// _Wios_init

#include <stdlib.h>
#include <windows.h>

#include "../dxdraw/initlib.h"
#include "../engine/camera.h"
#include "../engine/object.h"
#include "../engine/rd_main.h"
#include "../engine/waypoint.h"
#include "ai_radio.h"
#include "cm_main.h"
#include "cm_plr.h"
#include "events.h"
#include "gm_body.h"
#include "plr_car.h"
#include "settings.h"
#include "snd_main.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\ev_cops.cpp"

struct Sample
{
    char m_name[0x40];
    int m_index;
};

// GLOBAL: SPEL 0x004f65f0
Sample g_firstArrestSamples[2] = {{"ARREST_1A", 0}, {"ARREST_1B", 0}};

// GLOBAL: SPEL 0x004f6678
Sample g_secondArrestSamples[1] = {{"ARREST_2A", 0}};

// GLOBAL: SPEL 0x004f66c0
Sample g_thirdArrestSamples[2] = {{"ARREST_3A", 0}, {"ARREST_3B", 0}};

// GLOBAL: SPEL 0x00519ce0
int g_arrestMode = 0;

// GLOBAL: SPEL 0x00519ce4
int g_viewBeforeArrest = 0;

// GLOBAL: SPEL 0x00519cec
int g_cameraBeforeArrest = 0;

// GLOBAL: SPEL 0x00519cf0
DWORD g_arrestStart = 0;

// The number of arrests in this race. The third one ends it.
// GLOBAL: SPEL 0x00519cf4
int g_times_caught = 0;

// GLOBAL: SPEL 0x00519cf8
Sample* g_unk0x00519cf8 = 0;

// GLOBAL: SPEL 0x00519cfc
Sample* g_unk0x00519cfc = 0;

int FindChasingCop(int object); // 0x00403320

// It lies between cm_main.cpp and ev_cops.cpp, like all before 0x00428420, so the file is a guess.
// FUNCTION: SPEL 0x00428390
void ShowArrestMessage()
{
    switch (g_times_caught)
    {
    case 1:
        g_message = 49;
        break;
    case 2:
        g_message = 50;
        break;
    }
}

// FUNCTION: SPEL 0x004283c0
void SayCopChase(int object)
{
    g_copRadio.Say(1, object);
}

// FUNCTION: SPEL 0x004283e0
void SayCopGaveUp(int object)
{
    g_copRadio.Say(2, object);
}

// Never plays anything. PlayArrestSample does the same work for message 3 of the radio.
// FUNCTION: SPEL 0x00428400
int PlayGaveUpSample(int)
{
    return -1;
}

// FUNCTION: SPEL 0x00428410
void SayArrest()
{
    g_copRadio.Say(3, 0);
}

// FUNCTION: SPEL 0x00428420
int PlayArrestSample()
{
    int sample = -1;

    if (!GetSfxVolumeSetting())
        return -1;
    switch (g_times_caught)
    {
    case 1:
        sample = g_firstArrestSamples[rand() % 2].m_index;
        g_sndEngine.m_sources.Get(sample)->Play(0);
        break;
    case 2:
        sample = g_secondArrestSamples[rand() % 1].m_index;
        g_sndEngine.m_sources.Get(sample)->Play(0);
        break;
    case 3:
        sample = g_thirdArrestSamples[rand() % 2].m_index;
        g_sndEngine.m_sources.Get(sample)->Play(0);
        break;
    default:
        FatalError("%s (%d) Illegal value for g_times_caught: %d", SOURCE, 266, g_times_caught);
        break;
    }
    return sample;
}

// Behind the cop that caught the player, or above the road when there is none.
// FUNCTION: SPEL 0x004284d0
void PlaceArrestCamera()
{
    int camera = g_raceCameras.m_numbers[ARREST_CAMERA];
    Vector3 position, direction;

    g_cameras[camera].LockTarget(g_objects[g_playerObject].m_type, Vector3(0.0f, 20.0f, 0.0f));
    int cop = FindChasingCop(g_playerObject);
    if (cop == -1)
    {
        position = g_chunks[g_chunkOrder[g_objects[g_playerObject].m_chunk + 1]].m_position;
        position.y += 20.0f;
    }
    else
    {
        direction = g_objectTypes[g_objects[cop].m_type].m_position -
                    g_objectTypes[g_objects[g_playerObject].m_type].m_position;
        direction = Normalize(direction);
        position = direction * 40.0f + g_objectTypes[g_objects[cop].m_type].m_position;
        position.y += 30.0f;
    }
    if (g_cameras[camera].m_position_lock)
        g_cameras[camera].UnlockPosition();
    g_cameras[camera].SetPosition(position);
    g_cameras[camera].Update();
    SetCameraKind(ARREST_CAMERA);
}

// FUNCTION: SPEL 0x00428740
void InitArrest()
{
    g_times_caught++;
    g_viewBeforeArrest = g_view;
    g_cameraBeforeArrest = g_cameraKind;
    if (g_view == 3)
        g_objects[g_playerObject].m_isVisible = 1;
    PlaceArrestCamera();
    ShowArrestMessage();
    g_arrestMode = 0;
    SayArrest();
    g_arrestStart = GetTickCount();
}

// Takes 4 seconds.
// FUNCTION: SPEL 0x004287b0
int UpdateArrest()
{
    if (g_gameState != 8)
        return 1;
    if (g_times_caught >= 3)
    {
        g_gameOverCause = 2;
        SetGameState(6);
        return 1;
    }
    if (g_arrestMode)
    {
        FatalError("%s (%d) Illegal mode for cop sequence! Mode was:%d", SOURCE, 418, g_arrestMode);
        return 0;
    }
    return GetTickCount() - g_arrestStart >= 4000;
}

// FUNCTION: SPEL 0x00428820
void EndArrest()
{
    if (g_gameState == 8)
    {
        SetCameraKind(g_cameraBeforeArrest);
        SetView(g_viewBeforeArrest);
        SetGameState(0);
    }
}

// FUNCTION: SPEL 0x00428850
void FindSamples(Sample* samples, int count)
{
    for (int i = 0; i < count; i++)
    {
        samples[i].m_index = FindSample(samples[i].m_name);
        if (samples[i].m_index == -1)
            FatalError("%s (%d) Static sample %s not found!", SOURCE, 473, samples[i].m_name);
    }
}

// FUNCTION: SPEL 0x004288a0
void FindArrestSamples()
{
    FindSamples(g_firstArrestSamples, 2);
    FindSamples(g_secondArrestSamples, 1);
    FindSamples(g_thirdArrestSamples, 2);
    FindSamples(g_unk0x00519cf8, 0);
    FindSamples(g_unk0x00519cfc, 0);
}

// SYNTHETIC: SPEL 0x004288f0
// $CRT_CPP_Initializer
