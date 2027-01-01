// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
#ifndef PORT_DSOUND_H
#define PORT_DSOUND_H

// The part of DirectSound that the game uses, like ddraw.h.

#include <windows.h>
#include <mmsystem.h>
#include <d3dtypes.h>

#define MAKE_DSHRESULT(code) ((HRESULT) (0x88780000u | (code)))

#define DS_OK 0
#define DSERR_ALLOCATED MAKE_DSHRESULT(10)
#define DSERR_INVALIDCALL MAKE_DSHRESULT(50)
#define DSERR_PRIOLEVELNEEDED MAKE_DSHRESULT(70)
#define DSERR_BADFORMAT MAKE_DSHRESULT(100)
#define DSERR_NODRIVER MAKE_DSHRESULT(120)
#define DSERR_UNINITIALIZED MAKE_DSHRESULT(170)
#define DSERR_INVALIDPARAM E_INVALIDARG
#define DSERR_NOAGGREGATION ((HRESULT) 0x80040110u)
#define DSERR_OUTOFMEMORY E_OUTOFMEMORY
#define DSERR_UNSUPPORTED E_NOTIMPL

#define DSBCAPS_PRIMARYBUFFER 0x1
#define DSBCAPS_LOCSOFTWARE 0x8
#define DSBCAPS_CTRL3D 0x10
#define DSBCAPS_CTRLFREQUENCY 0x20
#define DSBCAPS_CTRLPAN 0x40
#define DSBCAPS_CTRLVOLUME 0x80
#define DSBCAPS_CTRLDEFAULT (DSBCAPS_CTRLFREQUENCY | DSBCAPS_CTRLPAN | DSBCAPS_CTRLVOLUME)
#define DSBLOCK_FROMWRITECURSOR 0x1
#define DSBPLAY_LOOPING 0x1
#define DSBSTATUS_PLAYING 0x1
#define DSSCL_EXCLUSIVE 3

struct DSBUFFERDESC
{
    DWORD dwSize;
    DWORD dwFlags;
    DWORD dwBufferBytes;
    DWORD dwReserved;
    WAVEFORMATEX* lpwfxFormat;
};

struct IDirectSoundBuffer : IUnknown
{
    virtual HRESULT GetFrequency(DWORD* frequency) = 0;
    virtual HRESULT GetStatus(DWORD* status) = 0;
    virtual HRESULT Lock(DWORD start, DWORD length, LPVOID* data1, DWORD* size1, LPVOID* data2, DWORD* size2,
                         DWORD flags) = 0;
    virtual HRESULT Play(DWORD reserved, DWORD priority, DWORD flags) = 0;
    virtual HRESULT SetCurrentPosition(DWORD position) = 0;
    virtual HRESULT SetFormat(const WAVEFORMATEX* format) = 0;
    virtual HRESULT SetFrequency(DWORD frequency) = 0;
    virtual HRESULT SetPan(LONG pan) = 0;
    virtual HRESULT SetVolume(LONG volume) = 0;
    virtual HRESULT Stop() = 0;
    virtual HRESULT Unlock(LPVOID data1, DWORD size1, LPVOID data2, DWORD size2) = 0;
};

struct IDirectSound3DBuffer : IUnknown
{
};

struct IDirectSound : IUnknown
{
    virtual HRESULT CreateSoundBuffer(const DSBUFFERDESC* description, IDirectSoundBuffer** buffer, IUnknown* outer) = 0;
    virtual HRESULT DuplicateSoundBuffer(IDirectSoundBuffer* buffer, IDirectSoundBuffer** duplicate) = 0;
    virtual HRESULT SetCooperativeLevel(HWND window, DWORD level) = 0;
};

typedef BOOL(CALLBACK* LPDSENUMCALLBACK)(GUID* guid, LPCSTR description, LPCSTR name, LPVOID context);

extern const GUID IID_IDirectSound3DBuffer;

HRESULT DirectSoundCreate(const GUID* guid, IDirectSound** directSound, IUnknown* outer);
HRESULT DirectSoundEnumerate(LPDSENUMCALLBACK callback, LPVOID context);

#endif
