// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 The Grachten Racer decomp contributors
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
// From the port of Grachten Racer (https://github.com/NL-Retro-Decomps/grachtenracer), changed for this game.
#include "mixer.h"

#include <SDL3/SDL.h>
#include <algorithm>
#include <math.h>
#include <mutex>
#include <stdio.h>
#include <string.h>

#include "port.h"

// These are never deleted: the game still deletes sounds after the end of main.
static auto& g_mutex = *new std::recursive_mutex;
static auto& g_voices = *new std::vector<Voice*>;
static SDL_AudioStream* g_stream;
static bool g_isStarted;
static bool g_isMuted;
static long long g_time; // without a sound card: until when the sounds have played

static void SDLCALL Fill(void*, SDL_AudioStream* stream, int size, int)
{
    float buffer[512 * 2];
    while (size > 0)
    {
        PortMixSound(buffer, 512);
        SDL_PutAudioStreamData(stream, buffer, sizeof(buffer));
        size -= sizeof(buffer);
    }
}

void PortStartSound()
{
    if (g_isStarted)
        return;
    g_isStarted = true;
    g_time = PortGetMicroseconds();
    SDL_AudioSpec format = {SDL_AUDIO_F32, 2, MIXER_RATE};
    if (SDL_InitSubSystem(SDL_INIT_AUDIO))
        g_stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &format, Fill, NULL);
    if (g_stream)
        SDL_ResumeAudioStreamDevice(g_stream);
    else
        fprintf(stderr, "No sound: %s\n", SDL_GetError());
}

void PortStopSound()
{
    SDL_DestroyAudioStream(g_stream); // closes the sound card too
    g_stream = NULL;
    g_isStarted = false;
}

void PortMuteSound(bool isMuted)
{
    PortLockSound();
    g_isMuted = isMuted;
    PortUnlockSound();
}

void PortAddVoice(Voice* voice)
{
    PortLockSound();
    g_voices.push_back(voice);
    PortUnlockSound();
}

void PortRemoveVoice(Voice* voice)
{
    PortLockSound();
    g_voices.erase(std::remove(g_voices.begin(), g_voices.end(), voice), g_voices.end());
    PortUnlockSound();
}

void PortLockSound()
{
    g_mutex.lock();
}

void PortUnlockSound()
{
    g_mutex.unlock();
}

static float GetSample(const Voice& voice, int place)
{
    const unsigned char* data = voice.m_data->data();
    if (voice.m_bits == 8)
        return (data[place] - 128) / 128.0f;
    short value;
    memcpy(&value, data + place * 2, sizeof(value));
    return value / 32768.0f;
}

static void MixVoice(Voice& voice, float* out, int count)
{
    const int length = voice.GetLength();
    if (!voice.m_isPlaying || !length)
    {
        voice.m_isPlaying = false;
        voice.m_isStarted = false;
        return;
    }
    if (!voice.m_isStarted)
    {
        voice.m_isStarted = true;
        voice.m_rateNow = voice.m_rate;
        voice.m_leftNow = voice.m_left;
        voice.m_rightNow = voice.m_right;
    }
    const float glide = 1.0f / (0.02f * MIXER_RATE); // most of the way in 20 ms
    const int channels = voice.m_channels;
    for (int i = 0; i < count; i++, out += 2)
    {
        if (voice.m_position >= length)
        {
            if (!voice.m_isLooping)
            {
                voice.m_isPlaying = false;
                voice.m_isStarted = false;
                voice.m_position = 0;
                return;
            }
            voice.m_position = fmod(voice.m_position, length);
        }
        voice.m_rateNow += (voice.m_rate - voice.m_rateNow) * glide;
        voice.m_leftNow += (voice.m_left - voice.m_leftNow) * glide;
        voice.m_rightNow += (voice.m_right - voice.m_rightNow) * glide;

        const int at = (int) voice.m_position;
        const int next = at + 1 < length ? at + 1 : voice.m_isLooping ? 0 : at;
        const float part = voice.m_position - at;
        float sides[2];
        for (int side = 0; side < 2; side++)
        {
            const int channel = channels == 2 ? side : 0;
            const float first = GetSample(voice, at * channels + channel);
            sides[side] = first + (GetSample(voice, next * channels + channel) - first) * part;
        }
        out[0] += sides[0] * voice.m_leftNow;
        out[1] += sides[1] * voice.m_rightNow;
        voice.m_position += (double) voice.m_rateNow / MIXER_RATE;
    }
}

// Many cars together get louder than a sound can be. What is too loud is bent, which is less harsh than cutting it off.
static float Limit(float value)
{
    const float knee = 0.8f;
    const float size = fabsf(value);
    if (size <= knee)
        return value;
    return copysignf(knee + (1.0f - knee) * tanhf((size - knee) / (1.0f - knee)), value);
}

void PortMixSound(float* out, int count)
{
    memset(out, 0, count * 2 * sizeof(float));
    PortLockSound();
    for (Voice* voice : g_voices)
        MixVoice(*voice, out, count);
    const bool isMuted = g_isMuted;
    PortUnlockSound();
    for (int i = 0; i < count * 2; i++)
        out[i] = isMuted ? 0.0f : Limit(out[i]);
}

void PortAdvanceSound()
{
    if (g_stream || !g_isStarted)
        return;
    const long long now = PortGetMicroseconds();
    float buffer[512 * 2];
    while (now - g_time >= 512 * 1000000LL / MIXER_RATE)
    {
        PortMixSound(buffer, 512);
        g_time += 512 * 1000000LL / MIXER_RATE;
    }
}
