// The police radio. Original file: RED\Game\prog\ai_radio.cpp. The functions before 0x00410da0
// and from 0x00411220 on have no message with its name, but they lie between its start-up functions
// and those of ai_wmap.cpp. The names are ours.
#include <iostream>

// GLOBAL: SPEL 0x00516cc1
// _Ios_init

// GLOBAL: SPEL 0x00516cc0
// _Wios_init

#include <string>

#include <stdlib.h>
#include <windows.h>

#include "../davisupportlib/format.h"
#include "../dxdraw/initlib.h"
#include "../engine/ifc_main.h"
#include "../engine/object.h"
#include "../engine/rd_main.h"
#include "../engine/waypoint.h"
#include "ai.h"
#include "ai_radio.h"
#include "events.h"
#include "gm_body.h"
#include "plr_car.h"
#include "settings.h"
#include "snd_main.h"
#include "vehicles.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\ai_radio.cpp"

const int PLACE_COUNT = 50;

int GetPoliceVolumeSetting();                              // 0x00433ff0
int FindChasingCop(int target);                            // 0x00403320
int GetObjectBehindPlayer();                               // 0x0040a980
int PlayGaveUpSample(int object);                          // 0x00428400
int PlayArrestSample();                                    // 0x00428420
int FileExists(const char* name);                          // 0x004937e0

// GLOBAL: SPEL 0x004f2b34
const char* g_collisionType = "RAC%dC%d";

// GLOBAL: SPEL 0x004f2b38
const char* g_passingType = "RAC%dP%d";

// GLOBAL: SPEL 0x004f2b3c
const char* g_collisionFile = "RAC%dC%d.WAV";

// GLOBAL: SPEL 0x004f2b40
const char* g_passingFile = "RAC%dP%d.WAV";

// GLOBAL: SPEL 0x004f2b44
const char* g_defaultCollision = "RACER_COLLISION";

// GLOBAL: SPEL 0x004f2b48
const char* g_defaultPassing = "POSITION_SWITCH";

// GLOBAL: SPEL 0x004f2b4c
const char* g_hornType = "HORN%d";

// GLOBAL: SPEL 0x00516ae0
CopRadio g_copRadio;

// FUNCTION: SPEL 0x00410b80
CopRadio::CopRadio()
{
    m_place = 0;
    m_sample = 0;
    m_state = 0;
    m_message = 0;
}

// FUNCTION: SPEL 0x00410c80
CopRadio::~CopRadio()
{
    m_sample = 0;
    m_state = 0;
}

// FUNCTION: SPEL 0x00410d70
int CopRadio::GetPlace()
{
    return m_place;
}

// FUNCTION: SPEL 0x00410d80
void CopRadio::SetPlace(int trigger)
{
    int place = FindPlace(trigger);
    if (place != -1)
        m_place = place;
}

// FUNCTION: SPEL 0x00410da0
void CopRadio::LoadCar(const Vehicle& vehicle)
{
    char carName[64];
    char typeName[64];
    char filename[64];
    char name[64];

    m_cars.Create(8);
    int car = vehicle.m_type;
    wsprintf(name, "RACER_%d", car);
    if (g_sndEngine.m_types.FindIndex(name) == -1)
        return;
    CSndType type = g_sndEngine.m_types.Get(name);
    std::string wav = type.m_filename;
    Log("COPRADIO:original wav = %s\n", wav.c_str());
    int length = wav.find('1');
    // The original gives the last three in the wrong order.
    ShowError(length < 64, "%s (%d) illegal wav name for car (%s)\n", wav.c_str(), SOURCE, 111);
    Log("COPRADIO:index= %d\n", length);
    wav.copy(carName, length);
    carName[length] = 0;
    Log("COPRADIO:carname= %s\n", carName);
    for (int i = 0; i < 8; i++)
    {
        wsprintf(typeName, "R%d%d", car, i);
        Log("COPRADIO: new typename= %s\n", typeName);
        wsprintf(filename, "%s%d.wav", carName, i + 1);
        Log("COPRADIO:new wavname= %s\n", filename);
        type.SetName(typeName);
        type.SetFilename(filename);
        Log("COPRADIO:Adding new cartype\n");
        g_sndEngine.m_types.Add(type);
        Log("COPRADIO:Creating soundsource\n");
        if (!m_cars.Add(g_sndEngine.AddSource(typeName)))
            break;
    }
}

// The place that a trigger in the road belongs to, or -1.
// FUNCTION: SPEL 0x00411190
int CopRadio::FindPlace(int trigger)
{
    switch (trigger)
    {
    case 48:
        return 0;
    case 49:
        return 1;
    case 50:
        return 2;
    case 51:
        return 3;
    case 52:
        return 4;
    case 53:
        return 5;
    case 54:
        return 6;
    case 55:
        return 7;
    case 56:
        return 8;
    case 57:
        return 9;
    }
    return -1;
}

// FUNCTION: SPEL 0x00411220
void CopRadio::LoadPlace(int place)
{
    // The original forgets the file and the line.
    if (place < 0 || place >= PLACE_COUNT)
        FatalError("%s:[%d]: Location (%d) out of range (%d)\n", place, PLACE_COUNT);
    if (m_places.IsLoaded(place))
    {
        Log("COPRADIO: location allready loaded\n");
        return;
    }
    char name[64];
    char filename[64];
    wsprintf(name, "CE%dL%d", g_stage, place);
    wsprintf(filename, "CE%dL%d.wav", g_stage, place);
    Log("COPRADIO:Loading location type %s and wav %s\n", name, filename);
    CSndType type = g_sndEngine.m_types.Get("COPRADIO");
    Log("COPRADIO:Got default type\n");
    type.SetName(name);
    type.SetFilename(filename);
    Log("COPRADIO:Adding new type\n");
    g_sndEngine.m_types.Add(type);
    Log("COPRADIO:Creating soundsource\n");
    if (!m_places.Set(place, g_sndEngine.AddSource(name)))
        Log("COPRADIO:Too many location samples, not adding location%d\n", place);
    Log("COPRADIO:done with location %d\n", place);
}

// FUNCTION: SPEL 0x00411540
void CopRadio::Load()
{
    int count = g_chunkOrderCount;
    std::string name;
    int i;

    Log("COPRADIO: Init\n");
    m_starts.Create(8);
    m_stays.Create(6);
    m_places.Create(PLACE_COUNT);
    m_blocks.Create(3);
    m_blockAnswers.Create(6);
    m_megaphone.Create(8);
    for (i = 0; i < 8; i++)
    {
        name = FormatString("START_PURSUIT_%d", i);
        Log("COPRADIO:Looking for sample %s\n", name.c_str());
        if (!m_starts.Add(FindSample(name.c_str())))
            break;
    }
    for (i = 0; i < 6; i++)
    {
        name = FormatString("CSTAY_%d", i);
        Log("COPRADIO:Looking for sample %s\n", name.c_str());
        if (!m_stays.Add(FindSample(name.c_str())))
            break;
    }
    for (i = 0; i < 3; i++)
    {
        name = FormatString("BLOCK_%d", i);
        Log("COPRADIO:Looking for sample %s\n", name.c_str());
        if (!m_blocks.Add(FindSample(name.c_str())))
            break;
    }
    for (i = 0; i < 6; i++)
    {
        name = FormatString("CBLOK_%d", i);
        Log("COPRADIO:Looking for sample %s\n", name.c_str());
        if (!m_blockAnswers.Add(FindSample(name.c_str())))
            break;
    }
    for (i = 0; i < 8; i++)
    {
        name = FormatString("MEGA_%d", i);
        Log("COPRADIO:Looking for sample %s\n", name.c_str());
        if (!m_megaphone.Add(FindSample(name.c_str())))
            break;
    }
    for (i = 0; i < count; i++)
    {
        int trigger = g_chunks[g_chunkOrder[i]].m_triggers[0];
        int place = FindPlace(trigger);
        Log("COPRADIO:found trigger %d which is location %d\n", trigger, place);
        if (place != -1)
        {
            Log("COPRADIO:Creating sound\n");
            LoadPlace(place);
        }
    }
    LoadRacers();
    SetPlace(48);
    g_sndEngine.SetGroupVolume(g_sndEngine.ParseGroups("COPS"), GetPoliceVolumeSetting());
}

// The original makes a type and does nothing with it.
// FUNCTION: SPEL 0x004119a0
int CopRadio::LoadHorn(int racer)
{
    CSndType type;
    std::string name;

    name = FormatString(g_hornType, racer + 1);
    if (!m_horns[racer].Add(g_sndEngine.AddSource(name.c_str())))
        return -1;
    return 0;
}

// FUNCTION: SPEL 0x00411b30
int CopRadio::LoadCollision(int racer, int index)
{
    CSndType type;
    std::string name;
    std::string filename;

    type = g_sndEngine.m_types.Get(g_defaultCollision);
    name = FormatString(g_collisionType, racer, index);
    filename = FormatString(g_collisionFile, racer, index);
    if (!FileExists(filename.c_str()))
        return -1;
    type.SetName(name);
    type.SetFilename(filename);
    g_sndEngine.m_types.Add(type);
    if (!m_collisions[racer].Add(g_sndEngine.m_sources.Add(name.c_str())))
        return -1;
    return 0;
}

// FUNCTION: SPEL 0x00411e70
int CopRadio::LoadPassing(int racer, int index)
{
    CSndType type;
    std::string name;
    std::string filename;

    type = g_sndEngine.m_types.Get(g_defaultPassing);
    name = FormatString(g_passingType, racer, index);
    filename = FormatString(g_passingFile, racer, index);
    if (!FileExists(filename.c_str()))
        return -1;
    type.SetName(name);
    type.SetFilename(filename);
    g_sndEngine.m_types.Add(type);
    if (!m_passings[racer].Add(g_sndEngine.m_sources.Add(name.c_str())))
        return -1;
    return 0;
}

// FUNCTION: SPEL 0x004121b0
void CopRadio::LoadRacers()
{
    for (int i = 0; i <= g_opponentCount; i++)
    {
        m_collisions[i].Create(16);
        m_horns[i].Create(16);
        m_passings[i].Create(16);
        int result = 0;
        int j;
        for (j = 0; result != -1 && j < 16; j++)
            result = LoadCollision(i, j);
        result = 0;
        for (j = 0; result != -1 && j < 16; j++)
            result = LoadPassing(i, j);
        LoadHorn(i);
    }
}

// FUNCTION: SPEL 0x00412230
void CopRadio::Say(int message, int object)
{
    int record;

    if (m_message == 0)
    {
        m_object = object;
        m_message = message;
    }
    switch (m_message)
    {
    case 1:
        if (m_state == 0)
        {
            m_sample = 0;
            m_state = 1;
        }
        break;
    case 2:
        if (m_state == 0)
        {
            m_sample = 0;
            m_state = 8;
        }
        break;
    case 3:
        if (m_state == 0)
        {
            m_sample = 0;
            m_state = 9;
        }
        break;
    case 4:
        if (m_state == 0)
        {
            m_sample = 0;
            m_state = 11;
        }
        break;
    case 5:
        if (m_state == 0)
        {
            m_sample = 0;
            m_state = 14;
        }
        break;
    case 6:
        record = FindAiRecord(object);
        if (record != -1 && record < g_opponentCount && m_state == 0)
        {
            m_state = 15;
            m_sample = 0;
            m_collision = &m_collisions[g_racers[record].m_unk0x00];
        }
        break;
    case 7:
        record = FindAiRecord(object);
        if (record != -1 && record < g_opponentCount && m_state == 0)
        {
            m_state = 17;
            m_sample = 0;
            m_passing = &m_passings[g_racers[record].m_unk0x00];
        }
        break;
    case 8:
        record = FindAiRecord(object);
        if (record != -1 && record < g_opponentCount && m_state == 0)
        {
            m_state = 19;
            m_sample = 0;
            m_horn = &m_horns[g_racers[record].m_unk0x00];
        }
        break;
    case 9:
        if (m_state == 0)
        {
            m_state = 21;
            m_sample = 0;
            m_passing = &m_passings[g_playerCar];
        }
        break;
    }
}

// FUNCTION: SPEL 0x00412460
void CopRadio::Reset()
{
    SetSoundVolume();
    SetMusicVolume();
    m_state = 0;
    m_message = 0;
}

// The music and the rest are softer during a message.
// FUNCTION: SPEL 0x00412480
void CopRadio::SetVolumes()
{
    int volume = GetSfxVolumeSetting() - 30;
    int musicVolume = GetMusicVolumeSetting() - 30;
    if (volume < 0)
        volume = 0;
    if (musicVolume < 0)
        musicVolume = 0;
    int groups = ~g_sndEngine.ParseGroups("MUSIC|COPS");
    g_sndEngine.SetGroupVolume(groups, volume);
    groups = g_sndEngine.ParseGroups("MUSIC");
    g_sndEngine.SetGroupVolume(groups, musicVolume);
}

// FUNCTION: SPEL 0x004124e0
void CopRadio::Update()
{
    int object;
    int sample;
    SampleList* list;

    switch (m_state)
    {
    case 1:
        if (m_starts.PlayNext(&m_sample))
        {
            SetVolumes();
            m_state = 2;
        }
        else
            Reset();
        return;
    case 2:
        if (!m_starts.IsPlaying())
            m_state = 3;
        return;
    case 3:
        if (m_cars.PlayNext(&m_sample))
        {
            SetVolumes();
            m_state = 4;
        }
        else
            Reset();
        return;
    case 4:
        if (!m_cars.IsPlaying())
            m_state = 5;
        return;
    case 5:
        if (m_places.Play(m_place, &m_sample))
        {
            SetVolumes();
            m_state = 6;
        }
        else
            Reset();
        return;
    case 6:
        if (!m_places.IsPlaying())
            m_state = 7;
        return;
    case 7:
        if (m_stays.PlayNext(&m_sample))
        {
            SetVolumes();
            m_state = 10;
        }
        else
            Reset();
        return;
    case 10:
        sample = m_sample;
        if (!g_sndEngine.m_sources.Get(sample)->IsPlaying())
            Reset();
        return;
    case 8:
        m_sample = PlayGaveUpSample(m_object);
        if (m_sample != -1)
        {
            SetVolumes();
            m_state = 10;
        }
        else
            Reset();
        return;
    case 9:
        m_sample = PlayArrestSample();
        if (m_sample != -1)
        {
            SetVolumes();
            m_state = 10;
        }
        else
            Reset();
        return;
    case 11:
        if (m_blocks.PlayNext(&m_sample))
        {
            SetVolumes();
            m_state = 12;
        }
        else
            Reset();
        return;
    case 12:
        if (!m_blocks.IsPlaying())
            m_state = 13;
        return;
    case 13:
        if (m_blockAnswers.PlayNext(&m_sample))
        {
            SetVolumes();
            m_state = 10;
        }
        else
            Reset();
        return;
    case 14:
        object = FindChasingCop(g_playerObject);
        if (object == -1)
        {
            if (m_megaphone.PlayNext(&m_sample))
            {
                SetVolumes();
                m_state = 10;
            }
            else
                Reset();
        }
        else if (m_megaphone.Next(&m_sample))
        {
            SetVolumes();
            PlaySoundAtObject(object, m_sample, 0);
            m_state = 10;
        }
        else
            Reset();
        return;
    case 15:
        if (m_collision->PlayNext(&m_sample))
            m_state = 16;
        else
            Reset();
        return;
    case 16:
        list = m_collision;
        break;
    case 17:
        if (m_passing->PlayNext(&m_sample))
            m_state = 18;
        else
            Reset();
        return;
    case 18:
        list = m_passing;
        break;
    case 19:
        if (m_horn->Next(&m_sample))
        {
            object = GetObjectBehindPlayer();
            if (object != -1)
            {
                m_state = 20;
                PlaySoundAtObject(object, m_sample, 0);
            }
        }
        else
            Reset();
        return;
    case 20:
        list = m_horn;
        break;
    case 21:
        if (m_passing->PlayNext(&m_sample))
            m_state = 22;
        else
            Reset();
        return;
    case 22:
        list = m_passing;
        break;
    default:
        Reset();
        return;
    }
    if (!list->IsPlaying())
        m_state = 10;
}

// FUNCTION: SPEL 0x00412860
SampleList::SampleList()
{
    m_size = 0;
    m_count = 0;
    m_current = 0;
    m_samples = 0;
}

// FUNCTION: SPEL 0x00412870
SampleList::~SampleList()
{
    if (m_samples)
        delete[] m_samples;
    m_size = 0;
    m_count = 0;
    m_current = 0;
}

// FUNCTION: SPEL 0x004128a0
bool SampleList::Add(int sample)
{
    if (m_count == m_size)
        return false;
    if (sample == -1)
        return false;
    m_samples[m_count] = sample;
    m_count++;
    return true;
}

// FUNCTION: SPEL 0x004128d0
bool SampleList::Set(int index, int sample)
{
    if (sample == -1 || index < 0 || index >= m_size)
        return false;
    if (!IsLoaded(index))
    {
        m_samples[index] = sample;
        m_count++;
    }
    return true;
}

// True for an empty place, so it is the wrong way round: the radio never loads the sound of a place.
// FUNCTION: SPEL 0x00412920
bool SampleList::IsLoaded(int index)
{
    if (m_samples[index] == -1)
        return true;
    return false;
}

// FUNCTION: SPEL 0x00412940
bool SampleList::Next(int* sample)
{
    if (m_count <= 0)
    {
        m_current = -1;
        return false;
    }
    m_current = (m_current + 1) % m_count;
    if (m_current < 0)
        return false;
    int next = m_samples[m_current];
    if (next < 0)
        return false;
    *sample = next;
    return true;
}

// FUNCTION: SPEL 0x00412990
bool SampleList::Create(int size)
{
    if (size == 0)
        return false;
    if (m_samples)
        delete[] m_samples;
    m_samples = new int[size];
    if (!m_samples)
        return false;
    m_size = size;
    for (int i = 0; i < m_size; i++)
        m_samples[i] = -1;
    m_current = rand() % m_size;
    return true;
}

// FUNCTION: SPEL 0x00412a00
bool SampleList::PlayNext(int* sample)
{
    int next;
    if (!Next(&next))
        return false;
    int source = m_samples[m_current];
    g_sndEngine.m_sources.Get(source)->Play(0);
    *sample = m_samples[m_current];
    return true;
}

// FUNCTION: SPEL 0x00412a50
bool SampleList::Play(int index, int* sample)
{
    if (m_count <= 0)
    {
        m_current = -1;
        return false;
    }
    m_current = index;
    if (m_current < 0)
        return false;
    if (m_samples[m_current] < 0)
        return false;
    g_sndEngine.m_sources.Get(m_samples[m_current])->Play(0);
    *sample = m_samples[m_current];
    return true;
}

// FUNCTION: SPEL 0x00412ac0
bool SampleList::IsPlaying()
{
    if (m_current < 0)
        return false;
    if (m_samples[m_current] < 0)
        return false;
    if (!g_sndEngine.m_sources.Get(m_samples[m_current])->IsPlaying())
        return false;
    return true;
}

// SYNTHETIC: SPEL 0x00412af0
// $CRT_CPP_Initializer
