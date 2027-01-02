// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 The Grachten Racer decomp contributors
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
// From the port of Grachten Racer (https://github.com/NL-Retro-Decomps/grachtenracer), changed for this game.
// What renderer.cpp does, with WebGL 2: SDL_GPU doesn't work in a browser.
#include <GLES3/gl3.h>
#include <GLES2/gl2ext.h>
#include <SDL3/SDL.h>
#include <stddef.h>
#include <string.h>

#include "commands.h"

// shaders/face.vert and face.frag for WebGL 2. The differences: WebGL measures the depth from -1 and not from 0, and
// gives the rows of a picture from the bottom. The y is turned around, so that the top row of a screen is the first
// one, as in the other renderer.
static const char g_vertexCode[] = R"(#version 300 es
layout(location = 0) in vec4 a_position;
layout(location = 1) in vec4 a_color;
layout(location = 2) in vec4 a_specular;
layout(location = 3) in vec2 a_texCoord;
out vec4 v_color;
out vec4 v_specular;
out vec2 v_texCoord;
void main()
{
    gl_Position = vec4(a_position.x, -a_position.y, 2.0 * a_position.z - a_position.w, a_position.w);
    v_color = a_color.bgra;
    v_specular = a_specular.bgra;
    v_texCoord = a_texCoord;
}
)";

static const char g_fragmentCode[] = R"(#version 300 es
precision highp float;
uniform sampler2D u_texture;
uniform vec4 u_fogColor;
uniform vec4 u_mix; // the mode, whether the texture has alpha, the least alpha, whether the fog is on
in vec4 v_color;
in vec4 v_specular;
in vec2 v_texCoord;
out vec4 o_color;
void main()
{
    vec4 color = v_color;
    vec4 texel = texture(u_texture, v_texCoord);
    if (u_mix.x > 0.0) {
        if (texel.a < u_mix.z) {
            discard;
        }
        if (u_mix.x > 1.5) {
            color = vec4(texel.rgb * color.rgb, u_mix.y > 0.0 ? texel.a : color.a);
        }
        else {
            color = vec4(texel.rgb, u_mix.y > 0.0 ? texel.a : 1.0);
        }
    }
    color.rgb += v_specular.rgb;
    if (u_mix.w > 0.0) {
        color.rgb = mix(u_fogColor.rgb, color.rgb, v_specular.a);
    }
    o_color = color;
}
)";

struct RenderTarget : TargetShape
{
    GLuint m_frame; // with the picture
    GLuint m_color;
    GLuint m_samplesFrame; // what is drawn on. With four samples in every pixel it is not the same as m_frame.
    GLuint m_samples;
    GLuint m_depth;
};

struct RenderTexture
{
    GLuint m_texture;
    bool m_hasAlpha;
    bool m_hasKey;
};

static SDL_GLContext g_context;
static SDL_Window* g_window;
static GLuint g_program;
static GLint g_fogPlace;
static GLint g_mixPlace;
static GLuint g_samplers[3]; // coarse, smooth, and for the enhanced picture
static GLuint g_vertexBuffer;
static RenderTexture* g_white; // for what has no texture

// Never deleted, like those of commands.h.
static auto& g_oldTextures = *new std::vector<RenderTexture*>;
static auto& g_oldTargets = *new std::vector<RenderTarget*>;

static GLuint CompileShader(GLenum type, const char* code)
{
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &code, NULL);
    glCompileShader(shader);
    GLint isCompiled = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &isCompiled);
    if (isCompiled)
        return shader;
    char text[512] = "";
    glGetShaderInfoLog(shader, sizeof(text), NULL, text);
    SDL_SetError("%s", text);
    return 0;
}

static bool CreateObjects(SDL_Window* window)
{
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
    // The pictures are made in targets of their own, so that of the page needs nothing.
    SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 0);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 0);
    g_context = window ? SDL_GL_CreateContext(window) : NULL;
    if (!g_context)
        return false;
    g_window = window;
    GLuint vertexShader = CompileShader(GL_VERTEX_SHADER, g_vertexCode);
    GLuint fragmentShader = CompileShader(GL_FRAGMENT_SHADER, g_fragmentCode);
    if (!vertexShader || !fragmentShader)
        return false;
    g_program = glCreateProgram();
    glAttachShader(g_program, vertexShader);
    glAttachShader(g_program, fragmentShader);
    glLinkProgram(g_program);
    GLint isLinked = 0;
    glGetProgramiv(g_program, GL_LINK_STATUS, &isLinked);
    if (!isLinked)
        return SDL_SetError("the shaders don't fit together");
    glUseProgram(g_program);
    g_fogPlace = glGetUniformLocation(g_program, "u_fogColor");
    g_mixPlace = glGetUniformLocation(g_program, "u_mix");

    glGenSamplers(3, g_samplers);
    for (int i = 0; i < 3; i++)
    {
        const GLint smaller[] = {GL_NEAREST, GL_LINEAR, GL_LINEAR_MIPMAP_LINEAR};
        glSamplerParameteri(g_samplers[i], GL_TEXTURE_MIN_FILTER, smaller[i]);
        glSamplerParameteri(g_samplers[i], GL_TEXTURE_MAG_FILTER, i ? GL_LINEAR : GL_NEAREST);
        glSamplerParameteri(g_samplers[i], GL_TEXTURE_WRAP_S, GL_REPEAT);
        glSamplerParameteri(g_samplers[i], GL_TEXTURE_WRAP_T, GL_REPEAT);
    }
    if (SDL_GL_ExtensionSupported("GL_EXT_texture_filter_anisotropic"))
    {
        float most = 1.0f;
        glGetFloatv(GL_MAX_TEXTURE_MAX_ANISOTROPY_EXT, &most);
        glSamplerParameterf(g_samplers[2], GL_TEXTURE_MAX_ANISOTROPY_EXT, SDL_min(most, 16.0f));
    }

    glGenBuffers(1, &g_vertexBuffer);
    glBindBuffer(GL_ARRAY_BUFFER, g_vertexBuffer);
    for (int i = 0; i < 4; i++)
        glEnableVertexAttribArray(i);
    const GLsizei size = sizeof(RenderVertex);
    glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, size, (void*) offsetof(RenderVertex, m_x));
    glVertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, GL_TRUE, size, (void*) offsetof(RenderVertex, m_color));
    glVertexAttribPointer(2, 4, GL_UNSIGNED_BYTE, GL_TRUE, size, (void*) offsetof(RenderVertex, m_specular));
    glVertexAttribPointer(3, 2, GL_FLOAT, GL_FALSE, size, (void*) offsetof(RenderVertex, m_u));

    const uint8_t white[4] = {255, 255, 255, 255};
    g_white = PortCreateTexture(1, 1, white, false, false);
    return g_white;
}

bool PortStartRenderer(SDL_Window* window)
{
    if (CreateObjects(window))
        return true;
    SDL_Log("Drawing: starting: %s", SDL_GetError());
    PortStopRenderer();
    return false;
}

static void DeletePictures(RenderTarget* target)
{
    if (target->m_samplesFrame != target->m_frame)
        glDeleteFramebuffers(1, &target->m_samplesFrame);
    glDeleteFramebuffers(1, &target->m_frame);
    glDeleteTextures(1, &target->m_color);
    glDeleteRenderbuffers(1, &target->m_samples);
    glDeleteRenderbuffers(1, &target->m_depth);
}

static void DeleteOld()
{
    for (RenderTexture* texture : g_oldTextures)
    {
        glDeleteTextures(1, &texture->m_texture);
        delete texture;
    }
    g_oldTextures.clear();
    for (RenderTarget* target : g_oldTargets)
    {
        DeletePictures(target);
        delete target;
    }
    g_oldTargets.clear();
}

void PortStopRenderer()
{
    if (!g_context)
        return;
    g_renderCommands.clear();
    g_renderVertices.clear();
    DeleteOld();
    // The rest goes with it.
    SDL_GL_DestroyContext(g_context);
    g_context = NULL;
    g_window = NULL;
}

bool PortHasRenderer()
{
    return g_context;
}

static GLuint MakeTexture(int width, int height, int levels)
{
    GLuint texture = 0;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexStorage2D(GL_TEXTURE_2D, levels, GL_RGBA8, width, height);
    return texture;
}

static void CreatePictures(RenderTarget* target, const PictureShape& shape)
{
    target->m_shape = shape;
    int width = shape.m_width;
    int height = shape.m_height;
    int samples = shape.m_hasSamples ? 4 : 0;
    target->m_color = MakeTexture(width, height, 1);
    glGenRenderbuffers(1, &target->m_depth);
    glBindRenderbuffer(GL_RENDERBUFFER, target->m_depth);
    glRenderbufferStorageMultisample(GL_RENDERBUFFER, samples, GL_DEPTH_COMPONENT32F, width, height);
    glGenFramebuffers(1, &target->m_frame);
    glBindFramebuffer(GL_FRAMEBUFFER, target->m_frame);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, target->m_color, 0);
    target->m_samples = 0;
    target->m_samplesFrame = target->m_frame;
    if (samples)
    {
        glGenRenderbuffers(1, &target->m_samples);
        glBindRenderbuffer(GL_RENDERBUFFER, target->m_samples);
        glRenderbufferStorageMultisample(GL_RENDERBUFFER, samples, GL_RGBA8, width, height);
        glGenFramebuffers(1, &target->m_samplesFrame);
        glBindFramebuffer(GL_FRAMEBUFFER, target->m_samplesFrame);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, target->m_samples);
    }
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, target->m_depth);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        SDL_Log("Drawing: no screen of %d by %d", width, height);
    glDisable(GL_SCISSOR_TEST);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glDepthMask(GL_TRUE);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClearDepthf(1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}

RenderTarget* PortCreateTarget(int width, int height)
{
    if (!g_context)
        return NULL;
    RenderTarget* target = new RenderTarget;
    target->m_gameWidth = width;
    target->m_gameHeight = height;
    CreatePictures(target, PortGetPlainShape(width, height));
    return target;
}

TargetShape& GetShape(RenderTarget* target)
{
    return *target;
}

// Commands that still have to go to the card can use these, so they go after them.
void PortDeleteTarget(RenderTarget* target)
{
    if (target && g_context)
        g_oldTargets.push_back(target);
}

void PortDeleteTexture(RenderTexture* texture)
{
    if (texture && g_context)
        g_oldTextures.push_back(texture);
}

RenderTexture* PortCreateTexture(int width, int height, const uint8_t* pixels, bool hasAlpha, bool hasKey)
{
    if (!g_context)
        return NULL;
    std::vector<TextureLevel> levels = MakeLevels(width, height, pixels);
    GLuint texture = MakeTexture(width, height, levels.size() + 1);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, width, height, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    for (size_t i = 0; i < levels.size(); i++)
        glTexSubImage2D(GL_TEXTURE_2D, i + 1, 0, 0, levels[i].m_width, levels[i].m_height, GL_RGBA, GL_UNSIGNED_BYTE,
                        levels[i].m_pixels.data());
    return new RenderTexture{texture, hasAlpha, hasKey};
}

static GLenum GetBlendFactor(int blend)
{
    static const GLenum factors[] = {
        GL_ONE, GL_ZERO, GL_ONE, GL_SRC_COLOR, GL_ONE_MINUS_SRC_COLOR, GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA,
        GL_DST_ALPHA, GL_ONE_MINUS_DST_ALPHA, GL_DST_COLOR, GL_ONE_MINUS_DST_COLOR};
    return blend >= 0 && blend < (int) SDL_arraysize(factors) ? factors[blend] : GL_ONE;
}

static void Switch(GLenum what, bool isOn)
{
    if (isOn)
        glEnable(what);
    else
        glDisable(what);
}

// The same choices as in renderer.cpp. WebGL can't draw only the sides of triangles, which the game does in a setting
// for its makers.
static void DrawOne(const Command& command)
{
    const RenderState& state = command.m_state;
    Switch(GL_BLEND, state.m_isBlended);
    glBlendFuncSeparate(GetBlendFactor(state.m_sourceBlend), GetBlendFactor(state.m_destinationBlend), GL_ZERO, GL_ONE);
    // The screen itself has no alpha.
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_FALSE);
    Switch(GL_DEPTH_TEST, state.m_testsDepth);
    glDepthFunc(GL_LEQUAL);
    glDepthMask(state.m_writesDepth);
    Switch(GL_CULL_FACE, !state.m_isLines);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW); // the other way around than in renderer.cpp, because the picture is made upside down

    const RenderTexture* texture = command.m_texture ? command.m_texture : g_white;
    glBindTexture(GL_TEXTURE_2D, texture->m_texture);
    glBindSampler(0, g_samplers[PortGetEnhanced().m_isSharp ? 2 : state.m_isSmooth]);
    float leastAlpha = state.m_skipsKey && texture->m_hasKey ? texture->m_hasAlpha ? 0.002f : 0.5f : 0.0f;
    glUniform4f(g_fogPlace, (state.m_fogColor >> 16 & 0xff) / 255.0f, (state.m_fogColor >> 8 & 0xff) / 255.0f,
                (state.m_fogColor & 0xff) / 255.0f, 1.0f);
    glUniform4f(g_mixPlace, command.m_texture ? state.m_mode : RENDER_PLAIN, texture->m_hasAlpha, leastAlpha,
                state.m_hasFog);
    glDrawArrays(state.m_isLines ? GL_LINES : GL_TRIANGLES, command.m_first, command.m_count);
}

static void Clear(const Command& command)
{
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glDepthMask(GL_TRUE);
    glClearColor((command.m_color >> 16 & 0xff) / 255.0f, (command.m_color >> 8 & 0xff) / 255.0f,
                 (command.m_color & 0xff) / 255.0f, 1.0f);
    glClear((command.m_clearsColor ? GL_COLOR_BUFFER_BIT : 0) | (command.m_clearsDepth ? GL_DEPTH_BUFFER_BIT : 0));
}

static void CopyOne(const Command& command)
{
    const RenderArea& part = command.m_part;
    const RenderArea& place = command.m_place;
    glBindFramebuffer(GL_READ_FRAMEBUFFER, command.m_from->m_frame);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, command.m_target->m_frame);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glBlitFramebuffer(part.m_left, part.m_top, part.m_left + part.m_width, part.m_top + part.m_height, place.m_left,
                      place.m_top, place.m_left + place.m_width, place.m_top + place.m_height, GL_COLOR_BUFFER_BIT,
                      GL_NEAREST);
}

// From the four samples in every pixel to the picture.
static void Resolve(const RenderTarget* target)
{
    if (!target || target->m_samplesFrame == target->m_frame)
        return;
    const PictureShape& shape = target->m_shape;
    glBindFramebuffer(GL_READ_FRAMEBUFFER, target->m_samplesFrame);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER, target->m_frame);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glBlitFramebuffer(0, 0, shape.m_width, shape.m_height, 0, 0, shape.m_width, shape.m_height, GL_COLOR_BUFFER_BIT,
                      GL_NEAREST);
}

static void Flush()
{
    if (!g_renderVertices.empty())
        glBufferData(GL_ARRAY_BUFFER, g_renderVertices.size() * sizeof(RenderVertex), g_renderVertices.data(),
                     GL_STREAM_DRAW);
    const RenderTarget* target = NULL;
    for (const Command& command : g_renderCommands)
    {
        if (command.m_type == COMMAND_COPY)
        {
            Resolve(target);
            CopyOne(command);
            target = NULL;
            continue;
        }
        if (command.m_target != target)
        {
            Resolve(target);
            target = command.m_target;
            glBindFramebuffer(GL_FRAMEBUFFER, target->m_samplesFrame);
            glViewport(0, 0, target->m_shape.m_width, target->m_shape.m_height);
        }
        if (command.m_type == COMMAND_CLEAR)
            Clear(command);
        else
            DrawOne(command);
    }
    Resolve(target);
    g_renderCommands.clear();
    g_renderVertices.clear();
    DeleteOld();
}

void ReshapeTarget(RenderTarget* target, const PictureShape& shape)
{
    Flush();
    DeletePictures(target);
    CreatePictures(target, shape);
}

bool ReadPixels(RenderTarget* target, uint8_t* pixels)
{
    Flush();
    glBindFramebuffer(GL_FRAMEBUFFER, target->m_frame);
    glReadPixels(0, 0, target->m_shape.m_width, target->m_shape.m_height, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    return true;
}

void PortWriteTarget(RenderTarget* target, const uint8_t* pixels)
{
    if (!target)
        return;
    Flush();
    PictureShape shape = PortGetPlainShape(target->m_gameWidth, target->m_gameHeight);
    if (!(target->m_shape == shape))
        ReshapeTarget(target, shape);
    glBindTexture(GL_TEXTURE_2D, target->m_color);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, shape.m_width, shape.m_height, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
}

void PortShowTarget(RenderTarget* target)
{
    if (!target)
        return;
    Flush();
    int width = 0;
    int height = 0;
    SDL_GetWindowSizeInPixels(g_window, &width, &height);
    RenderArea place = PortFitPicture(target->m_shape, width, height);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, target->m_frame);
    glBlitFramebuffer(0, 0, target->m_shape.m_width, target->m_shape.m_height, place.m_left,
                      place.m_top + place.m_height, place.m_left + place.m_width, place.m_top,
                      GL_COLOR_BUFFER_BIT, GL_LINEAR);
    SDL_GL_SwapWindow(g_window);
}
