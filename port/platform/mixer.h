// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 The Grachten Racer decomp contributors
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
// From the port of Grachten Racer (https://github.com/NL-Retro-Decomps/grachtenracer), changed for this game.
#ifndef PORT_MIXER_H
#define PORT_MIXER_H

#include <memory>
#include <vector>

// Mixes the sounds that play and gives them to SDL. directsound.cpp is what the game sees.

const int MIXER_RATE = 48000;

// How a sound plays. SDL mixes on a thread of its own, so use it only between PortLockSound and PortUnlockSound.
struct Voice
{
    std::shared_ptr<std::vector<unsigned char>> m_data; // as in a .wav file: 8 bits without a sign, or 16 with one
    int m_channels = 1;
    int m_bits = 8;
    int m_rate = 22050; // the pitch too: the game changes it
    bool m_isPlaying = false;
    bool m_isLooping = false;
    double m_position = 0; // in samples of all channels together
    float m_left = 1.0f;
    float m_right = 1.0f;

    int GetLength() const { return m_data->size() / (m_channels * m_bits / 8); }

    // What is heard now. It moves to what is asked, so that nothing clicks.
    bool m_isStarted = false;
    float m_rateNow = 0;
    float m_leftNow = 0;
    float m_rightNow = 0;
};

// Starts the sound, when that didn't happen yet. Without a sound card the sounds play in time, but nobody hears them.
void PortStartSound();
void PortStopSound();

void PortAddVoice(Voice* voice);
void PortRemoveVoice(Voice* voice);
void PortLockSound();
void PortUnlockSound();

// The next piece, left and right in turns, from -1 to 1. SDL asks for it; without a sound card the clock does.
void PortMixSound(float* out, int count);

// Goes on to where the sounds are now, when there is no sound card that does that.
void PortAdvanceSound();

#endif
