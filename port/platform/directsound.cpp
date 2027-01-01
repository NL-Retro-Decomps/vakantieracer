// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
// DirectSound: the sounds play in time, but nobody hears them yet.
#include <dsound.h>
#include <memory>
#include <vector>

#include "object.h"
#include "port.h"

const GUID IID_IDirectSound3DBuffer = {0x279afa86, 0x4981, 0x11ce, {0xa5, 0x21, 0x00, 0x20, 0xaf, 0x0b, 0xe5, 0x60}};

class SoundBuffer : public Object<IDirectSoundBuffer>
{
public:
    explicit SoundBuffer(const DSBUFFERDESC& description)
        : m_data(std::make_shared<std::vector<BYTE>>(description.dwBufferBytes)), m_3d(this)
    {
        m_originalFrequency = m_frequency = description.lpwfxFormat ? description.lpwfxFormat->nSamplesPerSec : 22050;
        m_blockAlign = description.lpwfxFormat ? description.lpwfxFormat->nBlockAlign : 1;
    }

    // A second one with the same sound.
    SoundBuffer(const SoundBuffer& other)
        : m_data(other.m_data), m_originalFrequency(other.m_originalFrequency), m_frequency(other.m_frequency),
          m_blockAlign(other.m_blockAlign), m_3d(this)
    {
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
        *frequency = m_frequency;
        return DS_OK;
    }
    HRESULT GetStatus(DWORD* status) override
    {
        Advance();
        *status = m_isPlaying ? DSBSTATUS_PLAYING : 0;
        return DS_OK;
    }
    HRESULT Lock(DWORD start, DWORD length, LPVOID* data1, DWORD* size1, LPVOID* data2, DWORD* size2, DWORD) override
    {
        DWORD size = m_data->size();
        if (start >= size || length > size)
            return DSERR_INVALIDPARAM;
        *data1 = m_data->data() + start;
        *size1 = __min(length, size - start);
        if (data2)
            *data2 = length > *size1 ? m_data->data() : NULL;
        if (size2)
            *size2 = length - *size1;
        return DS_OK;
    }
    HRESULT Unlock(LPVOID, DWORD, LPVOID, DWORD) override { return DS_OK; }
    HRESULT Play(DWORD, DWORD, DWORD flags) override
    {
        Advance();
        if (!m_isPlaying)
            m_time = PortGetMicroseconds();
        m_isPlaying = true;
        m_isLooping = flags & DSBPLAY_LOOPING;
        return DS_OK;
    }
    HRESULT Stop() override
    {
        Advance();
        m_isPlaying = false;
        return DS_OK;
    }
    HRESULT SetCurrentPosition(DWORD position) override
    {
        m_position = position;
        m_time = PortGetMicroseconds();
        return DS_OK;
    }
    HRESULT SetFormat(const WAVEFORMATEX*) override { return DS_OK; }
    HRESULT SetFrequency(DWORD frequency) override
    {
        Advance();
        m_frequency = frequency ? frequency : m_originalFrequency;
        return DS_OK;
    }
    HRESULT SetPan(LONG) override { return DS_OK; }
    HRESULT SetVolume(LONG) override { return DS_OK; }

private:
    // Goes on to where the sound is now.
    void Advance()
    {
        if (!m_isPlaying)
            return;
        long long now = PortGetMicroseconds();
        m_position += (now - m_time) * 1e-6 * m_frequency * m_blockAlign;
        m_time = now;
        double size = m_data->size();
        if (m_position < size)
            return;
        if (m_isLooping)
            m_position = size ? fmod(m_position, size) : 0;
        else
        {
            m_position = 0;
            m_isPlaying = false;
        }
    }

    std::shared_ptr<std::vector<BYTE>> m_data;
    DWORD m_originalFrequency;
    DWORD m_frequency;
    DWORD m_blockAlign;
    bool m_isPlaying = false;
    bool m_isLooping = false;
    double m_position = 0; // in bytes, at m_time
    long long m_time = 0;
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
