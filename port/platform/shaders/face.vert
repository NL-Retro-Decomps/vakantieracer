#version 450
// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 The Grachten Racer decomp contributors
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
// From the port of Grachten Racer (https://github.com/NL-Retro-Decomps/grachtenracer), changed for this game.

// A corner that direct3d.cpp already put in its place on the screen.

layout(location = 0) in vec4 a_position;
layout(location = 1) in vec4 a_color;    // blue, green, red, alpha
layout(location = 2) in vec4 a_specular; // the light on top of the texture, and 1 without fog to 0 when the fog hides it
layout(location = 3) in vec2 a_texCoord;

layout(location = 0) out vec4 v_color;
layout(location = 1) out vec4 v_specular;
layout(location = 2) out vec2 v_texCoord;

void main()
{
    gl_Position = a_position;
    v_color = a_color.bgra;
    v_specular = a_specular.bgra;
    v_texCoord = a_texCoord;
}
