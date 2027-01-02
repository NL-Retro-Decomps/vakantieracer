// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
#include "sounds.h"

#include <SDL3/SDL.h>
#include <algorithm>
#include <list>
#include <math.h>

#include "../platform/mixer.h"

namespace menu
{

struct Wave
{
    Voice m_voice;
    std::string m_name;
};

static std::list<Wave> g_waves;
static Wave* g_music;

int VolumeToDecibels(int volume)
{
    double quietest = log10(4000.0);
    double loudest = log10(100.0);
    int value = -(int) pow(10.0, (100 - volume) / 100.0 * (quietest - loudest) + loudest);
    return std::max(-4000, std::min(-100, value));
}

static float GetLoudness(int volume)
{
    return powf(10.0f, VolumeToDecibels(volume) / 2000.0f);
}

static Wave* Start(const Bytes& file, const std::string& name, int volume, bool isLooping)
{
    SDL_AudioSpec format;
    Uint8* samples = NULL;
    Uint32 size = 0;
    if (!SDL_LoadWAV_IO(SDL_IOFromConstMem(file.data(), file.size()), true, &format, &samples, &size))
        return NULL;
    Wave* wave = NULL;
    if ((format.format == SDL_AUDIO_U8 || format.format == SDL_AUDIO_S16LE) && format.channels <= 2 && size)
    {
        PortStartSound();
        g_waves.emplace_back();
        wave = &g_waves.back();
        wave->m_name = name;
        Voice& voice = wave->m_voice;
        voice.m_data = std::make_shared<Bytes>(samples, samples + size);
        voice.m_channels = format.channels;
        voice.m_bits = format.format == SDL_AUDIO_U8 ? 8 : 16;
        voice.m_rate = format.freq;
        voice.m_left = voice.m_right = GetLoudness(volume);
        voice.m_isLooping = isLooping;
        voice.m_isPlaying = true;
        PortAddVoice(&voice);
    }
    SDL_free(samples);
    return wave;
}

static void RemoveWaves(bool (*isWanted)(const Wave&, const std::string&), const std::string& name)
{
    PortAdvanceSound();
    for (auto wave = g_waves.begin(); wave != g_waves.end();)
    {
        PortLockSound();
        bool isOver = isWanted(*wave, name);
        PortUnlockSound();
        if (!isOver)
        {
            ++wave;
            continue;
        }
        PortRemoveVoice(&wave->m_voice);
        if (&*wave == g_music)
            g_music = NULL;
        wave = g_waves.erase(wave);
    }
}

void PlayMusic(const Bytes& file, int volume)
{
    if (!g_music)
        g_music = Start(file, "", volume, true);
}

void SetMusicVolume(int volume)
{
    if (!g_music)
        return;
    PortLockSound();
    g_music->m_voice.m_left = g_music->m_voice.m_right = GetLoudness(volume);
    PortUnlockSound();
}

void PlayWave(const Bytes& file, const std::string& name, int volume)
{
    RemoveWaves([](const Wave& wave, const std::string&) { return !wave.m_voice.m_isPlaying; }, "");
    Start(file, name, volume, false);
}

void StopWave(const std::string& name)
{
    if (!name.empty())
        RemoveWaves([](const Wave& wave, const std::string& wanted) { return wave.m_name == wanted; }, name);
}

void StopSounds()
{
    RemoveWaves([](const Wave&, const std::string&) { return true; }, "");
}

} // namespace menu
