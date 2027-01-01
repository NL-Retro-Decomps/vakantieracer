// The sounds. Original file: C:\libraries\dxdraw\Sound.cpp. The names are ours. The functions before
// 0x495600 lie between Rcpcx.cpp and it, so for these the file is a guess.
#include <stdio.h>
#include <string.h>
#include <windows.h>

#include <mmsystem.h>

#include "initlib.h"
#include "sound.h"

#define SOURCE "C:\\libraries\\dxdraw\\Sound.cpp"

const int SOUND_MODE_COUNT = 14;

const int ERROR_FILE_OPEN = 1000;
const int ERROR_FILE_READ = 1001;
const int ERROR_MEMORY = 2000;
const int ERROR_SOUND_DEVICE = 11001;
const int ERROR_SOUND_FORMAT = 11002;

// Added to the flags for playing: the sound is freed last.
const int SOUND_KEEP = 4;

enum SoundType
{
    SOUND_NORMAL,
    SOUND_3D
};

struct SoundDriver
{
    GUID m_guid;
    char m_description[100];
    char m_name[100];
};

struct SoundMode
{
    int m_frequency;
    int m_bits;
    int m_isStereo;
    int m_blockAlign;
};

// The start of a WAV file.
struct WaveHeader
{
    char m_unk0x00[0x16];
    short m_channels;
    int m_frequency;
    char m_bytesPerSecond[4];
    short m_blockAlign;
    short m_bits;
    char m_dataName[4]; // "data"
    int m_length;
};

int InitSoundMode(int count, int mode);            // 0x00495f30
FILE* OpenFileForReading(const char* name);        // 0x004935d0
void CloseFile(FILE* file);                        // 0x00493740
int SeekFile(FILE* file, int offset, int origin);  // 0x00493470

extern HWND g_window; // 0x0058b46c

// GLOBAL: SPEL 0x0050c2f8
SoundMode g_soundModes[SOUND_MODE_COUNT] = {
    {11025, 8, 0, 1},
    {11025, 8, 1, 2},
    {16000, 8, 0, 1},
    {16000, 8, 1, 2},
    {22050, 8, 0, 1},
    {22050, 8, 1, 2},
    {44100, 8, 0, 1},
    {44100, 8, 1, 2},
    {16000, 16, 0, 2},
    {16000, 16, 1, 4},
    {22050, 16, 0, 2},
    {22050, 16, 1, 4},
    {44100, 16, 0, 2},
    {44100, 16, 1, 4}};

// GLOBAL: SPEL 0x0050c3d8
int g_sb16Driver = -1;

// GLOBAL: SPEL 0x0050c3dc
int g_secondarySoundDriver = -1;

// GLOBAL: SPEL 0x0059075c
IDirectSound* g_directSound = 0;

// GLOBAL: SPEL 0x00590760
int g_soundBufferCount = 0;

// GLOBAL: SPEL 0x00590764
IDirectSoundBuffer* g_primaryBuffer = 0;

// GLOBAL: SPEL 0x00590768
SoundDriver* g_soundDrivers = 0;

// GLOBAL: SPEL 0x0059076c
SoundBuffer* g_soundBuffers = 0;

// GLOBAL: SPEL 0x0059077c
int g_maxSoundDriverCount = 0;

// GLOBAL: SPEL 0x00590780
int g_soundDriverCount = 0;

// GLOBAL: SPEL 0x00590784
int g_soundDriverListIsMade = 0;

// GLOBAL: SPEL 0x00590788
int g_soundEnabled = 0;

// GLOBAL: SPEL 0x0059078c
int g_directSoundIsMade = 0;

// GLOBAL: SPEL 0x00590790
int g_soundLevelIsSet = 0;

// GLOBAL: SPEL 0x00590794
int g_soundListIsMade = 0;

// GLOBAL: SPEL 0x00590798
int g_soundModeIsSet = 0;

// FUNCTION: SPEL 0x00495330
const char* GetDirectSoundError(int error)
{
    switch (error)
    {
    case DSERR_NOAGGREGATION:
        return "object doesn't support aggregation";
    case DSERR_UNSUPPORTED:
        return "this function is not supported at this time";
    case DSERR_OUTOFMEMORY:
        return "not enough memory free for the direct sound subsystem";
    case DSERR_ALLOCATED:
        return "request failed because resources (like priority level) were already allocated";
    case DSERR_INVALIDPARAM:
        return "invalid parameters passed to this function";
    case DSERR_INVALIDCALL:
        return "this function is not valid for the current state of the object";
    case DSERR_BADFORMAT:
        return "specified format is not supported";
    case DSERR_NODRIVER:
        return "no sound driver is installed/available";
    case DSERR_PRIOLEVELNEEDED:
        return "caller doesn't have the priority level needed for this function";
    case DSERR_UNINITIALIZED:
        return "unitialized error ; call the initialize function first";
    default:
        return "error unidentified";
    }
}

// The message has no values for its %s and %d.
// FUNCTION: SPEL 0x00495440
int MakeSoundDriverList(int count)
{
    if (!g_soundDriverListIsMade)
    {
        g_soundDrivers = (SoundDriver*)LocalAlloc(LPTR, count * sizeof(SoundDriver));
        if (!g_soundDrivers)
        {
            FatalError(" %s(%d) : not enough memory to retrieve driver info\n");
            return ERROR_MEMORY;
        }
        g_maxSoundDriverCount = count;
        g_soundDriverCount = 0;
        g_soundDriverListIsMade = 1;
    }
    return 0;
}

// Returns -1 when the list is full.
// FUNCTION: SPEL 0x004954a0
int NewSoundDriver()
{
    if (g_soundDriverCount < g_maxSoundDriverCount)
        return g_soundDriverCount++;
    return -1;
}

// DirectSound calls this for each driver.
// FUNCTION: SPEL 0x004954c0
BOOL CALLBACK AddSoundDriver(GUID* guid, const char* description, const char* name, void*)
{
    int index = NewSoundDriver();
    if (index == -1)
        return 0;
    Log("%s, %s\n", description, name);
    strcpy(g_soundDrivers[index].m_description, description);
    strcpy(g_soundDrivers[index].m_name, name);
    if (!_strcmpi(name, "SB16.VXD"))
    {
        Log("sb16 driver found %d\n", index);
        g_sb16Driver = index;
    }
    const char* extension = strrchr(name, '.');
    if (extension && !_strcmpi(extension, ".VXD"))
    {
        Log("secondary driver found %d\n", index);
        g_secondarySoundDriver = index;
    }
    if (guid)
        g_soundDrivers[index].m_guid = *guid;
    return 1;
}

// FUNCTION: SPEL 0x004955e0
int FindSoundDrivers()
{
    int result = MakeSoundDriverList(20);
    if (result)
        return result;
    DirectSoundEnumerate(AddSoundDriver, 0);
    return 0;
}

// Sets the format of the primary buffer and starts it.
// FUNCTION: SPEL 0x00495600
int SetSoundFormat(int frequency, int bits, int blockAlign, int isStereo)
{
    PCMWAVEFORMAT format;
    DSBUFFERDESC description;
    memset(&format, 0, sizeof(format));
    format.wf.wFormatTag = WAVE_FORMAT_PCM;
    format.wf.nChannels = isStereo ? 2 : 1;
    format.wf.nSamplesPerSec = frequency;
    format.wf.nBlockAlign = blockAlign;
    format.wf.nAvgBytesPerSec = frequency * blockAlign;
    format.wBitsPerSample = bits;
    memset(&description, 0, sizeof(description));
    description.dwSize = sizeof(description);
    description.dwFlags = DSBCAPS_PRIMARYBUFFER;
    description.dwBufferBytes = 0;
    description.lpwfxFormat = 0;
    HRESULT result = g_directSound->CreateSoundBuffer(&description, &g_primaryBuffer, 0);
    if (result != DS_OK)
    {
        Log(" %s(%d) : error creating sound buffer (%s)\n", SOURCE, 199, GetDirectSoundError(result));
        return ERROR_SOUND_FORMAT;
    }
    result = g_primaryBuffer->SetFormat((WAVEFORMATEX*)&format);
    if (result != DS_OK)
    {
        Log(" %s(%d) : error setting format (%s)\n", SOURCE, 204, GetDirectSoundError(result));
        return ERROR_SOUND_FORMAT;
    }
    result = g_primaryBuffer->Play(0, 0, DSBPLAY_LOOPING);
    if (result != DS_OK)
        FatalError(" %s(%d) : error starting primary sound buffer (%s)\n", SOURCE, 214, GetDirectSoundError(result));
    return 0;
}

// FUNCTION: SPEL 0x00495740
IDirectSoundBuffer* CreateSoundBuffer(int length, int frequency, int bits, int blockAlign, int isStereo)
{
    IDirectSoundBuffer* buffer;
    PCMWAVEFORMAT format;
    DSBUFFERDESC description;
    memset(&format, 0, sizeof(format));
    format.wf.wFormatTag = WAVE_FORMAT_PCM;
    format.wf.nChannels = isStereo ? 2 : 1;
    format.wf.nSamplesPerSec = frequency;
    format.wf.nBlockAlign = blockAlign;
    format.wf.nAvgBytesPerSec = frequency * blockAlign;
    format.wBitsPerSample = bits;
    memset(&description, 0, sizeof(description));
    description.dwSize = sizeof(description);
    description.dwFlags = DSBCAPS_CTRLDEFAULT | DSBCAPS_LOCSOFTWARE;
    description.dwBufferBytes = length;
    description.lpwfxFormat = (WAVEFORMATEX*)&format;
    HRESULT result = g_directSound->CreateSoundBuffer(&description, &buffer, 0);
    if (result != DS_OK)
        FatalError(" %s(%d) : error creating sound buffer (%s)\n", SOURCE, 291, GetDirectSoundError(result));
    return buffer;
}

// FUNCTION: SPEL 0x00495810
int CreateSoundBuffer3d(IDirectSoundBuffer** buffer, IDirectSound3DBuffer** buffer3d, int length, int frequency,
                        int bits, int blockAlign, int isStereo)
{
    PCMWAVEFORMAT format;
    DSBUFFERDESC description;
    memset(&format, 0, sizeof(format));
    format.wf.wFormatTag = WAVE_FORMAT_PCM;
    format.wf.nChannels = isStereo ? 2 : 1;
    format.wf.nSamplesPerSec = frequency;
    format.wf.nBlockAlign = blockAlign;
    format.wf.nAvgBytesPerSec = frequency * blockAlign;
    format.wBitsPerSample = bits;
    memset(&description, 0, sizeof(description));
    description.dwSize = sizeof(description);
    description.dwFlags = DSBCAPS_CTRL3D | DSBCAPS_CTRLFREQUENCY | DSBCAPS_CTRLVOLUME | DSBCAPS_LOCSOFTWARE;
    description.dwBufferBytes = length;
    description.lpwfxFormat = (WAVEFORMATEX*)&format;
    HRESULT result = g_directSound->CreateSoundBuffer(&description, buffer, 0);
    if (result != DS_OK)
        FatalError(" %s(%d) : error creating sound buffer (%s)\n", SOURCE, 322, GetDirectSoundError(result));
    result = (*buffer)->QueryInterface(IID_IDirectSound3DBuffer, (void**)buffer3d);
    if (result != DS_OK)
        FatalError(" %s(%d) : error creating 3d sound buffer (%s)\n", SOURCE, 326, GetDirectSoundError(result));
    return 0;
}

// FUNCTION: SPEL 0x00495910
IDirectSoundBuffer* DuplicateSoundBuffer(IDirectSoundBuffer* buffer)
{
    IDirectSoundBuffer* duplicate;
    HRESULT result = g_directSound->DuplicateSoundBuffer(buffer, &duplicate);
    if (result != DS_OK)
        FatalError(" %s(%d) : error duplicating sound buffer (%s)\n", SOURCE, 340, GetDirectSoundError(result));
    return duplicate;
}

// The check lets an index of g_soundBufferCount through, as do the ones below.
// FUNCTION: SPEL 0x00495950
int IsSoundPlaying(int index)
{
    DWORD status;
    if (!g_soundEnabled)
        return 0;
    if (index < 0 || index > g_soundBufferCount)
        FatalError(" %s(%d) : illegal sound buffer index %d [0..%d]\n", SOURCE, 367, index, g_soundBufferCount);
    if (!g_soundBuffers[index].m_isUsed)
        return 0;
    HRESULT result = g_soundBuffers[index].m_buffer->GetStatus(&status);
    if (result != DS_OK)
        FatalError(" %s(%d) : getting sound status failed %d (%s)\n", SOURCE, 375, index, GetDirectSoundError(result));
    if ((status & DSBSTATUS_PLAYING) == DSBSTATUS_PLAYING)
        return 1;
    return 0;
}

// FUNCTION: SPEL 0x004959f0
int StopSound(int index)
{
    DWORD status;
    if (!g_soundEnabled)
        return 0;
    if (index < 0 || index > g_soundBufferCount)
        FatalError(" %s(%d) : illegal sound buffer index %d [0..%d]\n", SOURCE, 482, index, g_soundBufferCount);
    if (!g_soundBuffers[index].m_isUsed)
        return 0;
    HRESULT result = g_soundBuffers[index].m_buffer->GetStatus(&status);
    if (result != DS_OK)
        FatalError(" %s(%d) : getting sound status failed %d (%s)\n", SOURCE, 490, index, GetDirectSoundError(result));
    if ((status & DSBSTATUS_PLAYING) != DSBSTATUS_PLAYING)
        return 0;
    result = g_soundBuffers[index].m_buffer->Stop();
    if (result != DS_OK)
        FatalError(" %s(%d) : error releasing sound buffer (%s)\n", SOURCE, 498, GetDirectSoundError(result));
    result = g_soundBuffers[index].m_buffer->SetCurrentPosition(0);
    if (result != DS_OK)
        FatalError(" %s(%d) : error releasing sound buffer (%s)\n", SOURCE, 501, GetDirectSoundError(result));
    return 1;
}

// FUNCTION: SPEL 0x00495b00
int StopAllSounds()
{
    if (!g_soundEnabled)
        return 0;
    for (int i = 0; i < g_soundBufferCount; i++)
    {
        if (g_soundBuffers[i].m_isUsed)
            StopSound(i);
    }
    return 0;
}

// FUNCTION: SPEL 0x00495b50
int ReleaseAllSounds()
{
    if (!g_soundEnabled)
        return 0;
    StopAllSounds();
    for (int i = 0; i < g_soundBufferCount; i++)
    {
        if (g_soundBuffers[i].m_isUsed)
        {
            if (g_soundBuffers[i].m_type == SOUND_3D)
                g_soundBuffers[i].m_buffer3d->Release();
            g_soundBuffers[i].m_buffer->Release();
            g_soundBuffers[i].m_isUsed = 0;
            g_soundBuffers[i].m_priority = 0;
        }
    }
    return 0;
}

// FUNCTION: SPEL 0x00495bd0
int UnloadSound(int index)
{
    if (g_soundEnabled)
    {
        if (index < 0 || index > g_soundBufferCount)
            FatalError(" %s(%d) : illegal sound buffer index %d [0..%d]\n", SOURCE, 577, index, g_soundBufferCount);
        if (g_soundBuffers[index].m_isUsed)
        {
            StopSound(index);
            g_soundBuffers[index].m_buffer->Release();
            g_soundBuffers[index].m_isUsed = 0;
            g_soundBuffers[index].m_priority = 0;
        }
    }
    return 0;
}

// Returns -1 when there is none. With isFree, only sounds that are not playing count. The second argument is not used.
// FUNCTION: SPEL 0x00495c60
int FindSound(const char* name, int, int first, int isFree)
{
    for (int i = first; i < g_soundBufferCount; i++)
    {
        if (g_soundBuffers[i].m_isUsed && !_strcmpi(g_soundBuffers[i].m_name, name) && (!isFree || !IsSoundPlaying(i)))
            return i;
    }
    return -1;
}

// Returns -1 when all are used.
// FUNCTION: SPEL 0x00495cd0
int FindFreeSound(int type)
{
    for (int i = 0; i < g_soundBufferCount; i++)
    {
        if (g_soundBuffers[i].m_type == type && !g_soundBuffers[i].m_isUsed)
            return i;
        Log("%d used %d\n", i, g_soundBuffers[i].m_isUsed);
    }
    return -1;
}

// Frees the sound with the lowest priority, but not the one to keep, and lowers the priority of the others.
// FUNCTION: SPEL 0x00495d30
int FreeSound(int keep)
{
    int index = 0;
    int i;
    if (keep == 0)
        index = 1;
    for (i = 0; i < g_soundBufferCount; i++)
    {
        if (i != index && i != keep && !IsSoundPlaying(i) &&
            g_soundBuffers[i].m_priority < g_soundBuffers[index].m_priority)
            index = i;
    }
    Log("deleting %d\n", index);
    HRESULT result = g_soundBuffers[index].m_buffer->Stop();
    if (result != DS_OK)
        FatalError(" %s(%d) : error releasing sound buffer (%s)\n", SOURCE, 674, GetDirectSoundError(result));
    g_soundBuffers[index].m_buffer->Release();
    g_soundBuffers[index].m_isUsed = 0;
    g_soundBuffers[index].m_priority = 0;
    for (i = 0; i < g_soundBufferCount; i++)
    {
        if (g_soundBuffers[i].m_priority != 10000 && i != index && g_soundBuffers[i].m_priority > 1)
            g_soundBuffers[i].m_priority--;
    }
    return index;
}

// FUNCTION: SPEL 0x00495e50
void CloseSound()
{
    Log("Exiting Sound Lib\n");
    if (g_soundEnabled)
    {
        Log("Deleting all sound buffers\n");
        ReleaseAllSounds();
        Log("release sound buffers\n");
        g_directSound->Release();
        Log("Discard xvga_sound buffer\n");
        LocalReAlloc(g_soundBuffers, 0, LMEM_MOVEABLE);
        g_soundEnabled = 0;
        g_directSoundIsMade = 0;
        g_soundLevelIsSet = 0;
        g_soundListIsMade = 0;
        g_soundModeIsSet = 0;
    }
}

// Tries the modes from the last one down, except mode 0. Returns 0 without sound.
// FUNCTION: SPEL 0x00495ed0
int OpenSound(int count)
{
    for (int mode = SOUND_MODE_COUNT - 1; mode > 0; mode--)
    {
        switch (InitSoundMode(count, mode))
        {
        case ERROR_SOUND_DEVICE:
            return 0;
        case ERROR_SOUND_FORMAT:
            break;
        default:
            Log("Sound mode used (%d): freq %d, bps %d, stereo %d\n", mode, g_soundModes[mode].m_frequency,
                g_soundModes[mode].m_bits, g_soundModes[mode].m_isStereo);
            return 1;
        }
    }
    return 0;
}

// FUNCTION: SPEL 0x00495f30
int InitSoundMode(int count, int mode)
{
    HRESULT result;
    FindSoundDrivers();
    if (!g_soundEnabled)
    {
        if (!g_directSoundIsMade)
        {
            if (g_sb16Driver != -1)
            {
                Log("Attempting to use sb16 driver\n");
                result = DirectSoundCreate(&g_soundDrivers[g_sb16Driver].m_guid, &g_directSound, 0);
                if (result != DS_OK)
                {
                    Log(" %s(%d) : error creating sound object (%s)\n", SOURCE, 827, GetDirectSoundError(result));
                    return ERROR_SOUND_DEVICE;
                }
                g_directSoundIsMade = 1;
                Log("Attempting to use sb16 driver succesful\n");
            }
            else if (g_secondarySoundDriver != -1)
            {
                Log("Attempting to use secondary driver\n");
                result = DirectSoundCreate(&g_soundDrivers[g_secondarySoundDriver].m_guid, &g_directSound, 0);
                if (result != DS_OK)
                {
                    Log(" %s(%d) : error creating sound object (%s)\n", SOURCE, 836, GetDirectSoundError(result));
                    return ERROR_SOUND_DEVICE;
                }
                g_directSoundIsMade = 1;
                Log("Attempting to use secondary (unknown) driver succesful\n");
            }
            else
            {
                Log("Using default driver\n");
                result = DirectSoundCreate(0, &g_directSound, 0);
                if (result != DS_OK)
                {
                    Log(" %s(%d) : error creating sound object (%s)\n", SOURCE, 844, GetDirectSoundError(result));
                    return ERROR_SOUND_DEVICE;
                }
                g_directSoundIsMade = 1;
                Log("Default driver init failure : No sound\n");
            }
        }
        if (!g_soundLevelIsSet)
        {
            // The message below gets 1, not the error.
            result = g_directSound->SetCooperativeLevel(g_window, DSSCL_EXCLUSIVE) != DS_OK;
            if (result)
            {
                Log(" %s(%d) : error setting the coop level (%s)\n", SOURCE, 855, GetDirectSoundError(result));
                return ERROR_SOUND_DEVICE;
            }
            g_soundLevelIsSet = 1;
        }
        if (!g_soundListIsMade)
        {
            g_soundBuffers = (SoundBuffer*)LocalAlloc(LPTR, count * sizeof(SoundBuffer));
            if (!g_soundBuffers)
                FatalError(" %s(%d) : not enough memory to create sound buffers\n", SOURCE, 863);
            g_soundListIsMade = 1;
        }
        g_soundBufferCount = count;
        for (int i = 0; i < count; i++)
        {
            g_soundBuffers[i].m_isUsed = 0;
            g_soundBuffers[i].m_priority = 0;
            g_soundBuffers[i].m_type = SOUND_NORMAL;
            g_soundBuffers[i].m_owner = -1;
        }
        if (mode < 0 || mode >= SOUND_MODE_COUNT)
            FatalError(" %s(%d) : error illegal sound mode selected\n");
        if (mode != SOUND_MODE_COUNT && !g_soundModeIsSet)
        {
            if (SetSoundFormat(g_soundModes[mode].m_frequency, g_soundModes[mode].m_bits,
                               g_soundModes[mode].m_blockAlign, g_soundModes[mode].m_isStereo))
                return ERROR_SOUND_FORMAT;
            Log("setting sound format %dHz %dbits %s\n", g_soundModes[mode].m_frequency, g_soundModes[mode].m_bits,
                g_soundModes[mode].m_isStereo ? "STEREO" : "MONO");
            g_soundModeIsSet = 1;
        }
        g_soundEnabled = 1;
    }
    return 0;
}

// FUNCTION: SPEL 0x004961e0
int SetSoundFrequency(int index, int frequency)
{
    if (g_soundEnabled)
    {
        if (index < 0 || index > g_soundBufferCount)
            FatalError(" %s(%d) : sound buffer index illegal %d\n", SOURCE, 1026, index);
        if (g_soundBuffers[index].m_isUsed)
        {
            if ((frequency < 100 || frequency > 100000) && frequency != 0)
                FatalError(" %s(%d) : attempt at setting buffer %d to illegal sound frequency %dHz\n", SOURCE, 1036,
                           index, frequency);
            HRESULT result = g_soundBuffers[index].m_buffer->SetFrequency(frequency);
            if (result != DS_OK)
                FatalError(" %s(%d) : sound buffer index illegal %d (%s)\n", SOURCE, 1040, index,
                           GetDirectSoundError(result));
        }
    }
    return 0;
}

// FUNCTION: SPEL 0x004962a0
int GetSoundFrequency(int index)
{
    DWORD frequency;
    if (!g_soundEnabled)
        return 0;
    if (index < 0 || index > g_soundBufferCount)
        FatalError(" %s(%d) : sound buffer index illegal %d\n", SOURCE, 1069, index);
    if (!g_soundBuffers[index].m_isUsed)
        return 0;
    HRESULT result = g_soundBuffers[index].m_buffer->GetFrequency(&frequency);
    if (result != DS_OK)
        FatalError(" %s(%d) : sound buffer index illegal %d (%s)\n", SOURCE, 1078, index, GetDirectSoundError(result));
    return frequency;
}

// FUNCTION: SPEL 0x00496330
int SetSoundVolume(int index, int volume)
{
    if (g_soundEnabled)
    {
        if (index < 0 || index > g_soundBufferCount)
            FatalError(" %s(%d) : sound buffer index illegal %d\n", SOURCE, 1108, index);
        if (g_soundBuffers[index].m_isUsed)
        {
            if (volume < -10000 || volume > -100)
                FatalError(" %s(%d) : attempt at setting buffer %d to illegal volume %dDb\n", SOURCE, 1118, index,
                           volume);
            HRESULT result = g_soundBuffers[index].m_buffer->SetVolume(volume);
            if (result != DS_OK)
                FatalError(" %s(%d) : sound buffer index illegal %d (%s)\n", SOURCE, 1122, index,
                           GetDirectSoundError(result));
        }
    }
    return 0;
}

// FUNCTION: SPEL 0x004963f0
int SetSoundPanning(int index, int pan)
{
    if (g_soundEnabled)
    {
        if (index < 0 || index > g_soundBufferCount)
            FatalError(" %s(%d) : sound buffer index illegal %d\n", SOURCE, 1188, index);
        if (g_soundBuffers[index].m_type == SOUND_3D)
            FatalError(" %s(%d) : type sound buffer %d index illegal for panning \n", SOURCE, 1193, index);
        if (g_soundBuffers[index].m_isUsed)
        {
            if (pan < -10000 || pan > 10000)
                FatalError(" %s(%d) : attempt at setting buffer %d to pan %dDb\n", SOURCE, 1203, index, pan);
            HRESULT result = g_soundBuffers[index].m_buffer->SetPan(pan);
            if (result != DS_OK)
                FatalError(" %s(%d) : sound buffer index illegal %d (%s)\n", SOURCE, 1207, index,
                           GetDirectSoundError(result));
        }
    }
    return 0;
}

// Fills the buffer from the file. With an offset of -1 it reads from where the file is.
// FUNCTION: SPEL 0x004964d0
int ReadSound(int index, FILE* file, int length, int offset)
{
    void* data1;
    void* data2;
    DWORD size1;
    DWORD size2;
    if (offset != -1)
    {
        if (SeekFile(file, offset, SEEK_SET))
            return ERROR_FILE_READ;
    }
    HRESULT result =
        g_soundBuffers[index].m_buffer->Lock(0, length, &data1, &size1, &data2, &size2, DSBLOCK_FROMWRITECURSOR);
    if (result != DS_OK)
        FatalError(" %s(%d) : error locking sound buffer (%d) (%s)\n", SOURCE, 1275, index,
                   GetDirectSoundError(result));
    if (size1 > 0)
    {
        if (fread(data1, size1, 1, file) != 1)
            return ERROR_FILE_READ;
    }
    if (size2 > 0)
    {
        if (fread(data2, size2, 1, file) != 1)
            return ERROR_FILE_READ;
    }
    result = g_soundBuffers[index].m_buffer->Unlock(data1, size1, data2, size2);
    if (result != DS_OK)
        FatalError(" %s(%d) : error unlocking sound buffer (%d) (%s)\n", SOURCE, 1294, index,
                   GetDirectSoundError(result));
    return 0;
}

// FUNCTION: SPEL 0x00496600
int LoadSound(const char* path, int index)
{
    WaveHeader header;
    if (g_soundEnabled)
    {
        FILE* file = OpenFileForReading(path);
        if (!file)
        {
            Log("[%s]\n", path);
            return ERROR_FILE_OPEN;
        }
        if (fread(&header, sizeof(header), 1, file) != 1)
        {
            CloseFile(file);
            return ERROR_FILE_READ;
        }
        int length = header.m_length;
        int isStereo = header.m_channels > 1;
        Log("file        : %s\n", path);
        Log("bufferlength:%d\n", length);
        Log("samplerate  :%d\n", header.m_frequency);
        Log("bpps        :%d\n", header.m_bits);
        Log("align       :%d stereo %d\n", header.m_blockAlign, isStereo);
        g_soundBuffers[index].m_length = length;
        if (g_soundBuffers[index].m_type == SOUND_NORMAL)
        {
            g_soundBuffers[index].m_buffer = CreateSoundBuffer(length, header.m_frequency, header.m_bits,
                                                               header.m_blockAlign, isStereo);
            if (!g_soundBuffers[index].m_buffer)
                return ERROR_MEMORY;
        }
        else
        {
            if (CreateSoundBuffer3d(&g_soundBuffers[index].m_buffer, &g_soundBuffers[index].m_buffer3d, length,
                                    header.m_frequency, header.m_bits, header.m_blockAlign, isStereo))
                return ERROR_MEMORY;
        }
        ReadSound(index, file, length, sizeof(header));
        CloseFile(file);
    }
    return 0;
}

// Uses a second buffer when the sound is already playing. Returns the index of the sound.
// FUNCTION: SPEL 0x00496790
int PlaySoundFile(const char* path, int volume, int flags)
{
    if (!g_soundEnabled)
        return -1;
    int index = FindSound(path, 0, 0, 0);
    if (index == -1)
    {
        index = FindFreeSound(SOUND_NORMAL);
        if (index == -1)
            index = FreeSound(-1);
        Log("new buffer used %d\n", index);
        if (LoadSound(path, index))
            return -1;
        g_soundBuffers[index].m_isUsed = 1;
        strcpy(g_soundBuffers[index].m_name, path);
    }
    else
    {
        int original = index;
        if (IsSoundPlaying(index))
        {
            index = FindSound(path, 0, index + 1, 1);
            if (index == -1)
            {
                index = FindFreeSound(SOUND_NORMAL);
                if (index == -1)
                    index = FreeSound(original);
                if (index == original)
                    FatalError(" %s(%d) : duplicate buffers\n", SOURCE, 1526);
                Log("duplicate used %d\n", index);
                g_soundBuffers[index].m_isUsed = 1;
                strcpy(g_soundBuffers[index].m_name, path);
                g_soundBuffers[index].m_buffer = DuplicateSoundBuffer(g_soundBuffers[original].m_buffer);
            }
        }
    }
    if (flags & SOUND_KEEP)
    {
        g_soundBuffers[index].m_priority = 1000000;
        flags -= SOUND_KEEP;
    }
    else
        g_soundBuffers[index].m_priority = g_soundBufferCount;
    if (!IsSoundPlaying(index))
    {
        SetSoundVolume(index, volume);
        HRESULT result = g_soundBuffers[index].m_buffer->Play(0, 0, flags);
        if (result != DS_OK)
            FatalError(" %s(%d) : error playing sound %d (%s)\n", SOURCE, 1547, index, GetDirectSoundError(result));
    }
    Log("playing %s buffer %d\n", path, index);
    return index;
}

// The same without playing.
// FUNCTION: SPEL 0x004969d0
int LoadSoundFile(const char* path, int flags)
{
    if (!g_soundEnabled)
        return -1;
    int index = FindSound(path, 0, 0, 0);
    if (index == -1)
    {
        index = FindFreeSound(SOUND_NORMAL);
        if (index == -1)
            index = FreeSound(-1);
        Log("new buffer used %d\n", index);
        if (LoadSound(path, index))
            return -1;
        g_soundBuffers[index].m_isUsed = 1;
        strcpy(g_soundBuffers[index].m_name, path);
    }
    else
    {
        int original = index;
        if (IsSoundPlaying(index))
        {
            index = FindSound(path, 0, index + 1, 1);
            if (index == -1)
            {
                index = FindFreeSound(SOUND_NORMAL);
                if (index == -1)
                    index = FreeSound(original);
                if (index == original)
                    FatalError(" %s(%d) : duplicate buffers\n", SOURCE, 1604);
                Log("duplicate used %d\n", index);
                g_soundBuffers[index].m_isUsed = 1;
                strcpy(g_soundBuffers[index].m_name, path);
                g_soundBuffers[index].m_buffer = DuplicateSoundBuffer(g_soundBuffers[original].m_buffer);
            }
        }
    }
    if (flags & SOUND_KEEP)
        g_soundBuffers[index].m_priority = 1000000;
    else
        g_soundBuffers[index].m_priority = g_soundBufferCount;
    return index;
}

// FUNCTION: SPEL 0x00496ba0
void SetSoundOwner(int index, int owner)
{
    if (g_soundEnabled)
    {
        if (index < 0 || index > g_soundBufferCount)
            FatalError(" %s(%d) : sound buffer index illegal %d\n", SOURCE, 1642, index);
        g_soundBuffers[index].m_owner = owner;
    }
}

// FUNCTION: SPEL 0x00496bf0
int GetSoundOwner(int index)
{
    if (!g_soundEnabled)
        return -1;
    if (index < 0 || index > g_soundBufferCount)
        FatalError(" %s(%d) : sound buffer index illegal %d\n", SOURCE, 1667, index);
    return g_soundBuffers[index].m_owner;
}
