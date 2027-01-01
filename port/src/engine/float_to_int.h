// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
#ifndef FLOAT_TO_INT_H
#define FLOAT_TO_INT_H

#include <math.h>

// Rounds to the nearest whole number. The original has assembly for it.
inline void FloatToInt(int& result, float value)
{
    result = lrintf(value);
}

#endif
