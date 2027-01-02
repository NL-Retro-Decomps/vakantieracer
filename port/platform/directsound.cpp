// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
// DirectSound: gives the sounds of the game to the mixer.
#include <dsound.h>
#include <math.h>
#include <memory>
#include <vector>

#include "mixer.h"
#include "object.h"

const GUID IID_IDirectSound3DBuffer = {0x279afa86, 0x4981, 0x11ce, {0xa5, 0x21, 0x00, 0x20, 0xaf, 0x0b, 0xe5, 0x60}};

// Hundredths of a decibel, 0 or less, as the number to multiply with.
static float ToFactor(LONG decibels)
{
    return decibels <= -10000 ? 0.0f : powf(10.0f, decibels / 2000.0f);
}

class SoundBuffer : public Object<IDirectSoundBuffer>
{
public:
    explicit SoundBuffer(const DSBUFFERDESC& description) : m_3d(this)
    {
        m_voice.m_data = std::make_shared<std::vector<BYTE>>(description.dwBufferBytes);
        if (const WAVEFORMATEX* format = description.lpwfxFormat)
        {
            m_voice.m_channels = format->nChannels;
            m_voice.m_bits = format->wBitsPerSample;
            m_voice.m_rate = format->nSamplesPerSec;
        }
        m_originalFrequency = m_voice.m_rate;
        PortAddVoice(&m_voice);
    }

    // A second one with the same sound, and the volume of the first.
    SoundBuffer(const SoundBuffer& other) : m_originalFrequency(other.m_originalFrequency), m_3d(this)
    {
        Locker locker;
        m_voice = other.m_voice;
        m_voice.m_isPlaying = m_voice.m_isStarted = false;
        m_voice.m_position = 0;
        m_volume = other.m_volume;
        m_pan = other.m_pan;
        PortAddVoice(&m_voice);
    }

    HRESULT QueryInterface(const GUID& id, void** object) override
    {
        if (id != IID_IDirectSound3DBuffer)
            return Object::QueryInterface(id, object);
        *object = static_cast<IDirectSound3DBuffer*>(&m_3d);
        AddRef();
        return DS_OK;
    }
    HRESULT GetFrequency(DWORD* frequency) override
    {
        *frequency = m_voice.m_rate;
        return DS_OK;
    }
    HRESULT GetStatus(DWORD* status) override
    {
        Locker locker;
        *status = m_voice.m_isPlaying ? DSBSTATUS_PLAYING : 0;
        return DS_OK;
    }
    HRESULT Lock(DWORD start, DWORD length, LPVOID* data1, DWORD* size1, LPVOID* data2, DWORD* size2, DWORD) override
    {
        DWORD size = m_voice.m_data->size();
        if (start >= size || length > size)
            return DSERR_INVALIDPARAM;
        *data1 = m_voice.m_data->data() + start;
        *size1 = __min(length, size - start);
        if (data2)
            *data2 = length > *size1 ? m_voice.m_data->data() : NULL;
        if (size2)
            *size2 = length - *size1;
        return DS_OK;
    }
    HRESULT Unlock(LPVOID, DWORD, LPVOID, DWORD) override { return DS_OK; }
    HRESULT Play(DWORD, DWORD, DWORD flags) override
    {
        Locker locker;
        m_voice.m_isPlaying = true;
        m_voice.m_isLooping = flags & DSBPLAY_LOOPING;
        return DS_OK;
    }
    HRESULT Stop() override
    {
        Locker locker;
        m_voice.m_isPlaying = false;
        m_voice.m_isStarted = false;
        return DS_OK;
    }
    HRESULT SetCurrentPosition(DWORD position) override
    {
        Locker locker;
        m_voice.m_position = position / (m_voice.m_channels * m_voice.m_bits / 8);
        return DS_OK;
    }
    HRESULT SetFormat(const WAVEFORMATEX*) override { return DS_OK; }
    HRESULT SetFrequency(DWORD frequency) override
    {
        Locker locker;
        m_voice.m_rate = frequency ? frequency : m_originalFrequency;
        return DS_OK;
    }
    HRESULT SetPan(LONG pan) override
    {
        m_pan = pan;
        UpdateSides();
        return DS_OK;
    }
    HRESULT SetVolume(LONG volume) override
    {
        m_volume = volume;
        UpdateSides();
        return DS_OK;
    }

private:
    struct Locker
    {
        Locker()
        {
            PortLockSound();
            PortAdvanceSound();
        }
        ~Locker() { PortUnlockSound(); }
    };

    ~SoundBuffer() override { PortRemoveVoice(&m_voice); }

    // To the right means that the left side gets softer, and the other way round.
    void UpdateSides()
    {
        Locker locker;
        m_voice.m_left = ToFactor(m_volume) * ToFactor(-__max(m_pan, 0));
        m_voice.m_right = ToFactor(m_volume) * ToFactor(__min(m_pan, 0));
    }

    Voice m_voice;
    DWORD m_originalFrequency;
    LONG m_volume = 0;
    LONG m_pan = 0;
    SideOf<IDirectSound3DBuffer> m_3d;
};

class DirectSound : public Object<IDirectSound>
{
public:
    HRESULT CreateSoundBuffer(const DSBUFFERDESC* description, IDirectSoundBuffer** buffer, IUnknown*) override
    {
        *buffer = new SoundBuffer(*description);
        return DS_OK;
    }
    HRESULT DuplicateSoundBuffer(IDirectSoundBuffer* buffer, IDirectSoundBuffer** duplicate) override
    {
        *duplicate = new SoundBuffer(*static_cast<SoundBuffer*>(buffer));
        return DS_OK;
    }
    HRESULT SetCooperativeLevel(HWND, DWORD) override { return DS_OK; }
};

HRESULT DirectSoundCreate(const GUID*, IDirectSound** directSound, IUnknown*)
{
    PortStartSound();
    *directSound = new DirectSound;
    return DS_OK;
}

HRESULT DirectSoundEnumerate(LPDSENUMCALLBACK callback, LPVOID context)
{
    callback(NULL, "Primary Sound Driver", "", context);
    return DS_OK;
}

// The volume knobs of Windows: there are none, and the game goes on without them.
UINT mixerGetNumDevs()
{
    return 0;
}

MMRESULT mixerOpen(HMIXER*, UINT, DWORD, DWORD, DWORD)
{
    return MMSYSERR_BADDEVICEID;
}

MMRESULT mixerClose(HMIXER)
{
    return MMSYSERR_INVALHANDLE;
}

MMRESULT mixerGetLineInfo(HMIXEROBJ, MIXERLINE*, DWORD)
{
    return MMSYSERR_INVALHANDLE;
}

MMRESULT mixerGetLineControls(HMIXEROBJ, MIXERLINECONTROLS*, DWORD)
{
    return MMSYSERR_INVALHANDLE;
}

MMRESULT mixerGetControlDetails(HMIXEROBJ, MIXERCONTROLDETAILS*, DWORD)
{
    return MMSYSERR_INVALHANDLE;
}

MMRESULT mixerSetControlDetails(HMIXEROBJ, MIXERCONTROLDETAILS*, DWORD)
{
    return MMSYSERR_INVALHANDLE;
}
