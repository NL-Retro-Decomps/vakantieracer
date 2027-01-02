// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
#ifndef MENU_SOUNDS_H
#define MENU_SOUNDS_H

#include <string>

#include "forms.h"

namespace menu
{

// The sounds of the menu. Volumes go from 0 to 100, as the sliders.

// A .wav file, again and again until StopSounds.
void PlayMusic(const Bytes& file, int volume);
void SetMusicVolume(int volume);

// Once. The name is for StopWave.
void PlayWave(const Bytes& file, const std::string& name, int volume);
void StopWave(const std::string& name);

void StopSounds();

// How much quieter that is, in hundredths of a decibel: from -100 for 100 to -4000 for 0.
int VolumeToDecibels(int volume);

} // namespace menu

#endif
