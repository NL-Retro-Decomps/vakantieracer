// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
#ifndef PORT_MMSYSTEM_H
#define PORT_MMSYSTEM_H

// The format of sounds and the volume knobs of Windows.

#include <windows.h>

typedef UINT MMRESULT;
typedef struct HMIXER__* HMIXER;
typedef struct HMIXEROBJ__* HMIXEROBJ;

#define WAVE_FORMAT_PCM 1

#pragma pack(push, 1)
struct WAVEFORMAT
{
    WORD wFormatTag;
    WORD nChannels;
    DWORD nSamplesPerSec;
    DWORD nAvgBytesPerSec;
    WORD nBlockAlign;
};
struct PCMWAVEFORMAT
{
    WAVEFORMAT wf;
    WORD wBitsPerSample;
};
struct WAVEFORMATEX
{
    WORD wFormatTag;
    WORD nChannels;
    DWORD nSamplesPerSec;
    DWORD nAvgBytesPerSec;
    WORD nBlockAlign;
    WORD wBitsPerSample;
    WORD cbSize;
};
#pragma pack(pop)

#define MMSYSERR_NOERROR 0
#define MMSYSERR_BADDEVICEID 2
#define MMSYSERR_INVALHANDLE 5
#define MMSYSERR_NODRIVER 6
#define MMSYSERR_INVALFLAG 10
#define MMSYSERR_INVALPARAM 11
#define MIXERR_INVALLINE 1024
#define MIXERR_INVALCONTROL 1025

#define MIXERLINE_COMPONENTTYPE_DST_SPEAKERS 4
#define MIXERLINE_COMPONENTTYPE_DST_WAVEIN 7
#define MIXERLINE_COMPONENTTYPE_DST_VOICEIN 8
#define MIXERLINE_COMPONENTTYPE_SRC_LINE 0x1002
#define MIXERLINE_COMPONENTTYPE_SRC_MICROPHONE 0x1003
#define MIXERLINE_COMPONENTTYPE_SRC_SYNTHESIZER 0x1004
#define MIXERLINE_COMPONENTTYPE_SRC_COMPACTDISC 0x1005
#define MIXERLINE_COMPONENTTYPE_SRC_WAVEOUT 0x1008
#define MIXERCONTROL_CONTROLTYPE_VOLUME 0x50030001
#define MIXERCONTROL_CONTROLTYPE_BASS 0x50030002
#define MIXERCONTROL_CONTROLTYPE_TREBLE 0x50030003
#define MIXER_GETLINEINFOF_COMPONENTTYPE 3
#define MIXER_GETLINECONTROLSF_ONEBYTYPE 2

struct MIXERLINE
{
    DWORD cbStruct;
    DWORD dwDestination;
    DWORD dwSource;
    DWORD dwLineID;
    DWORD fdwLine;
    DWORD dwUser;
    DWORD dwComponentType;
    DWORD cChannels;
    DWORD cConnections;
    DWORD cControls;
};

struct MIXERCONTROL
{
    DWORD cbStruct;
    DWORD dwControlID;
    DWORD dwControlType;
    DWORD fdwControl;
    DWORD cMultipleItems;
    char szShortName[16];
    char szName[64];
    union
    {
        struct
        {
            LONG lMinimum;
            LONG lMaximum;
        };
        DWORD dwReserved[6];
    } Bounds;
    DWORD m_metrics[6];
};

struct MIXERLINECONTROLS
{
    DWORD cbStruct;
    DWORD dwLineID;
    union
    {
        DWORD dwControlID;
        DWORD dwControlType;
    };
    DWORD cControls;
    DWORD cbmxctrl;
    MIXERCONTROL* pamxctrl;
};

struct MIXERCONTROLDETAILS
{
    DWORD cbStruct;
    DWORD dwControlID;
    DWORD cChannels;
    union
    {
        HWND hwndOwner;
        DWORD cMultipleItems;
    };
    DWORD cbDetails;
    LPVOID paDetails;
};

struct MIXERCONTROLDETAILS_UNSIGNED
{
    DWORD dwValue;
};

UINT mixerGetNumDevs();
MMRESULT mixerOpen(HMIXER* mixer, UINT device, DWORD callback, DWORD instance, DWORD flags);
MMRESULT mixerClose(HMIXER mixer);
MMRESULT mixerGetLineInfo(HMIXEROBJ mixer, MIXERLINE* line, DWORD flags);
MMRESULT mixerGetLineControls(HMIXEROBJ mixer, MIXERLINECONTROLS* controls, DWORD flags);
MMRESULT mixerGetControlDetails(HMIXEROBJ mixer, MIXERCONTROLDETAILS* details, DWORD flags);
MMRESULT mixerSetControlDetails(HMIXEROBJ mixer, MIXERCONTROLDETAILS* details, DWORD flags);


#endif
