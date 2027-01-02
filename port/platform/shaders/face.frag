#version 450
// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 The Grachten Racer decomp contributors
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
// From the port of Grachten Racer (https://github.com/NL-Retro-Decomps/grachtenracer), changed for this game.

layout(set = 2, binding = 0) uniform sampler2D u_texture;

layout(set = 3, binding = 0) uniform Mix {
    vec4 u_fogColor;
    float u_mode;     // 0 without a texture, 1 only the texture, 2 the texture times the color
    float u_hasAlpha; // whether the texture has alpha
    float u_leastAlpha; // of the texture: a pixel with less has the color that is not drawn
    float u_isFogOn;
};

layout(location = 0) in vec4 v_color;
layout(location = 1) in vec4 v_specular;
layout(location = 2) in vec2 v_texCoord;

layout(location = 0) out vec4 o_color;

void main()
{
    vec4 color = v_color;
    vec4 texel = texture(u_texture, v_texCoord);
    if (u_mode > 0.0) {
        if (texel.a < u_leastAlpha) {
            discard;
        }
        if (u_mode > 1.5) {
            color = vec4(texel.rgb * color.rgb, u_hasAlpha > 0.0 ? texel.a : color.a);
        }
        else {
            color = vec4(texel.rgb, u_hasAlpha > 0.0 ? texel.a : 1.0);
        }
    }
    color.rgb += v_specular.rgb;
    if (u_isFogOn > 0.0) {
        color.rgb = mix(u_fogColor.rgb, color.rgb, v_specular.a);
    }
    o_color = color;
}
