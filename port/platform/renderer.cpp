// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 The Grachten Racer decomp contributors
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
// From the port of Grachten Racer (https://github.com/NL-Retro-Decomps/grachtenracer), changed for this game.
#include "renderer.h"

#include <SDL3/SDL.h>
#include <map>
#include <stddef.h>
#include <string.h>
#include <vector>

#include "commands.h"
#include "shaders/shaders.h"

static const SDL_GPUTextureFormat COLOR_FORMAT = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;

struct RenderTarget : TargetShape
{
    SDL_GPUTexture* m_color;
    SDL_GPUTexture* m_samples; // with four in every pixel, which go to the one above; or NULL
    SDL_GPUTexture* m_depth;
    bool m_isFresh; // nothing was drawn on it yet
};

struct RenderTexture
{
    SDL_GPUTexture* m_texture;
    bool m_hasAlpha;
    bool m_hasKey;
};

struct Mix // as in face.frag
{
    float m_fogColor[4];
    float m_mode;
    float m_hasAlpha;
    float m_leastAlpha;
    float m_isFogOn;
};

static SDL_GPUDevice* g_device;
static SDL_Window* g_window;
static SDL_GPUShader* g_vertexShader;
static SDL_GPUShader* g_fragmentShader;
static SDL_GPUSampler* g_samplers[3]; // coarse, smooth, and for the enhanced picture
static SDL_GPUTextureFormat g_depthFormat = SDL_GPU_TEXTUREFORMAT_D32_FLOAT;
static RenderTexture* g_white; // for what has no texture
static auto& g_pipelines = *new std::map<int, SDL_GPUGraphicsPipeline*>;

// Never deleted, like those of commands.h.
static auto& g_oldTextures = *new std::vector<RenderTexture*>;
static auto& g_oldTargets = *new std::vector<RenderTarget*>;

static SDL_GPUBuffer* g_vertexBuffer;
static SDL_GPUTransferBuffer* g_vertexTransfer;
static Uint32 g_vertexBytes;

static void Complain(const char* what)
{
    static int count = 0;
    if (count++ < 10)
        SDL_Log("Drawing: %s: %s", what, SDL_GetError());
}

static SDL_GPUShader* CreateShader(SDL_GPUShaderStage stage, const uint32_t* code, size_t size, int count)
{
    SDL_GPUShaderCreateInfo info = {};
    info.code = (const Uint8*) code;
    info.code_size = size;
    info.entrypoint = "main";
    info.format = SDL_GPU_SHADERFORMAT_SPIRV;
    info.stage = stage;
    info.num_samplers = count;
    info.num_uniform_buffers = count;
    return SDL_CreateGPUShader(g_device, &info);
}

static bool CreateObjects(SDL_Window* window)
{
    g_device = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV, false, NULL);
    if (!g_device || (window && !SDL_ClaimWindowForGPUDevice(g_device, window)))
        return false;
    g_window = window;
    g_vertexShader = CreateShader(SDL_GPU_SHADERSTAGE_VERTEX, g_face_vert, sizeof(g_face_vert), 0);
    g_fragmentShader = CreateShader(SDL_GPU_SHADERSTAGE_FRAGMENT, g_face_frag, sizeof(g_face_frag), 1);
    for (int i = 0; i < 3; i++)
    {
        SDL_GPUSamplerCreateInfo info = {};
        info.min_filter = info.mag_filter = i ? SDL_GPU_FILTER_LINEAR : SDL_GPU_FILTER_NEAREST;
        info.address_mode_u = info.address_mode_v = info.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_REPEAT;
        if (i == 2)
        {
            info.mipmap_mode = SDL_GPU_SAMPLERMIPMAPMODE_LINEAR;
            info.max_lod = TEXTURE_LEVELS - 1;
            info.enable_anisotropy = true;
            info.max_anisotropy = 16.0f;
        }
        g_samplers[i] = SDL_CreateGPUSampler(g_device, &info);
    }
    // Every card has one of the two.
    if (!SDL_GPUTextureSupportsFormat(g_device, g_depthFormat, SDL_GPU_TEXTURETYPE_2D,
                                      SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET))
        g_depthFormat = SDL_GPU_TEXTUREFORMAT_D24_UNORM;
    const uint8_t white[4] = {255, 255, 255, 255};
    g_white = PortCreateTexture(1, 1, white, false, false);
    return g_vertexShader && g_fragmentShader && g_samplers[0] && g_samplers[1] && g_samplers[2] && g_white;
}

bool PortStartRenderer(SDL_Window* window)
{
    if (CreateObjects(window))
        return true;
    Complain("starting");
    PortStopRenderer();
    return false;
}

static void ReleasePictures(RenderTarget* target)
{
    for (SDL_GPUTexture* picture : {target->m_color, target->m_samples, target->m_depth})
        SDL_ReleaseGPUTexture(g_device, picture);
}

static void DeleteOld()
{
    for (RenderTexture* texture : g_oldTextures)
    {
        SDL_ReleaseGPUTexture(g_device, texture->m_texture);
        delete texture;
    }
    g_oldTextures.clear();
    for (RenderTarget* target : g_oldTargets)
    {
        ReleasePictures(target);
        delete target;
    }
    g_oldTargets.clear();
}

void PortStopRenderer()
{
    if (!g_device)
        return;
    SDL_WaitForGPUIdle(g_device);
    g_renderCommands.clear();
    g_renderVertices.clear();
    PortDeleteTexture(g_white);
    g_white = NULL;
    DeleteOld();
    for (auto& pipeline : g_pipelines)
        SDL_ReleaseGPUGraphicsPipeline(g_device, pipeline.second);
    g_pipelines.clear();
    SDL_ReleaseGPUShader(g_device, g_vertexShader);
    SDL_ReleaseGPUShader(g_device, g_fragmentShader);
    for (SDL_GPUSampler* sampler : g_samplers)
        SDL_ReleaseGPUSampler(g_device, sampler);
    SDL_ReleaseGPUBuffer(g_device, g_vertexBuffer);
    SDL_ReleaseGPUTransferBuffer(g_device, g_vertexTransfer);
    g_vertexBuffer = NULL;
    g_vertexTransfer = NULL;
    g_vertexBytes = 0;
    if (g_window)
        SDL_ReleaseWindowFromGPUDevice(g_device, g_window);
    SDL_DestroyGPUDevice(g_device);
    g_device = NULL;
    g_window = NULL;
}

bool PortHasRenderer()
{
    return g_device;
}

static bool HasSamples()
{
    return SDL_GPUTextureSupportsSampleCount(g_device, COLOR_FORMAT, SDL_GPU_SAMPLECOUNT_4) &&
        SDL_GPUTextureSupportsSampleCount(g_device, g_depthFormat, SDL_GPU_SAMPLECOUNT_4);
}

static void CreatePictures(RenderTarget* target, const PictureShape& shape)
{
    target->m_shape = shape;
    SDL_GPUTextureCreateInfo info = {};
    info.type = SDL_GPU_TEXTURETYPE_2D;
    info.format = COLOR_FORMAT;
    info.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
    info.width = shape.m_width;
    info.height = shape.m_height;
    info.layer_count_or_depth = 1;
    info.num_levels = 1;
    target->m_color = SDL_CreateGPUTexture(g_device, &info);
    target->m_samples = NULL;
    if (shape.m_hasSamples && HasSamples())
    {
        info.sample_count = SDL_GPU_SAMPLECOUNT_4;
        info.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET;
        target->m_samples = SDL_CreateGPUTexture(g_device, &info);
        if (!target->m_samples)
            info.sample_count = SDL_GPU_SAMPLECOUNT_1;
    }
    info.format = g_depthFormat;
    info.usage = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET;
    target->m_depth = SDL_CreateGPUTexture(g_device, &info);
    target->m_isFresh = true;
    if (!target->m_color || !target->m_depth)
        Complain("making a screen");
}

RenderTarget* PortCreateTarget(int width, int height)
{
    if (!g_device)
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
    if (target && g_device)
        g_oldTargets.push_back(target);
}

void PortDeleteTexture(RenderTexture* texture)
{
    if (texture && g_device)
        g_oldTextures.push_back(texture);
}

static bool UploadPixels(SDL_GPUTexture* texture, int level, int width, int height, const uint8_t* pixels)
{
    SDL_GPUTransferBufferCreateInfo info = {};
    info.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
    info.size = width * height * 4;
    SDL_GPUTransferBuffer* transfer = SDL_CreateGPUTransferBuffer(g_device, &info);
    void* memory = transfer ? SDL_MapGPUTransferBuffer(g_device, transfer, false) : NULL;
    SDL_GPUCommandBuffer* commands = memory && texture ? SDL_AcquireGPUCommandBuffer(g_device) : NULL;
    if (!commands)
    {
        Complain("sending a picture");
        SDL_ReleaseGPUTransferBuffer(g_device, transfer);
        return false;
    }
    memcpy(memory, pixels, info.size);
    SDL_UnmapGPUTransferBuffer(g_device, transfer);
    SDL_GPUCopyPass* pass = SDL_BeginGPUCopyPass(commands);
    SDL_GPUTextureTransferInfo source = {};
    source.transfer_buffer = transfer;
    SDL_GPUTextureRegion place = {};
    place.texture = texture;
    place.mip_level = level;
    place.w = width;
    place.h = height;
    place.d = 1;
    SDL_UploadToGPUTexture(pass, &source, &place, false);
    SDL_EndGPUCopyPass(pass);
    SDL_SubmitGPUCommandBuffer(commands);
    SDL_ReleaseGPUTransferBuffer(g_device, transfer);
    return true;
}

RenderTexture* PortCreateTexture(int width, int height, const uint8_t* pixels, bool hasAlpha, bool hasKey)
{
    if (!g_device)
        return NULL;
    SDL_GPUTextureCreateInfo info = {};
    info.type = SDL_GPU_TEXTURETYPE_2D;
    info.format = COLOR_FORMAT;
    info.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER;
    info.width = width;
    info.height = height;
    info.layer_count_or_depth = 1;
    std::vector<TextureLevel> levels = MakeLevels(width, height, pixels);
    info.num_levels = levels.size() + 1;
    SDL_GPUTexture* texture = SDL_CreateGPUTexture(g_device, &info);
    bool isSent = UploadPixels(texture, 0, width, height, pixels);
    for (size_t i = 0; isSent && i < levels.size(); i++)
        isSent = UploadPixels(texture, i + 1, levels[i].m_width, levels[i].m_height, levels[i].m_pixels.data());
    if (!isSent)
    {
        SDL_ReleaseGPUTexture(g_device, texture);
        return NULL;
    }
    return new RenderTexture{texture, hasAlpha, hasKey};
}

static SDL_GPUBlendFactor GetBlendFactor(int blend)
{
    static const SDL_GPUBlendFactor factors[] = {
        SDL_GPU_BLENDFACTOR_ONE, SDL_GPU_BLENDFACTOR_ZERO, SDL_GPU_BLENDFACTOR_ONE, SDL_GPU_BLENDFACTOR_SRC_COLOR,
        SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_COLOR, SDL_GPU_BLENDFACTOR_SRC_ALPHA,
        SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA, SDL_GPU_BLENDFACTOR_DST_ALPHA,
        SDL_GPU_BLENDFACTOR_ONE_MINUS_DST_ALPHA, SDL_GPU_BLENDFACTOR_DST_COLOR,
        SDL_GPU_BLENDFACTOR_ONE_MINUS_DST_COLOR};
    return blend >= 0 && blend < (int) SDL_arraysize(factors) ? factors[blend] : SDL_GPU_BLENDFACTOR_ONE;
}

static SDL_GPUGraphicsPipeline* GetPipeline(const RenderState& state, bool hasSamples)
{
    int key = state.m_isLines | state.m_isWireframe << 1 | state.m_isBlended << 2 | state.m_testsDepth << 3 |
        state.m_writesDepth << 4 | hasSamples << 5;
    if (state.m_isBlended)
        key |= (state.m_sourceBlend & 0xff) << 8 | (state.m_destinationBlend & 0xff) << 16;
    auto found = g_pipelines.find(key);
    if (found != g_pipelines.end())
        return found->second;

    SDL_GPUVertexBufferDescription buffer = {};
    buffer.pitch = sizeof(RenderVertex);
    SDL_GPUVertexAttribute attributes[4] = {};
    for (int i = 0; i < 4; i++)
        attributes[i].location = i;
    attributes[0].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4;
    attributes[1].format = SDL_GPU_VERTEXELEMENTFORMAT_UBYTE4_NORM;
    attributes[1].offset = offsetof(RenderVertex, m_color);
    attributes[2].format = SDL_GPU_VERTEXELEMENTFORMAT_UBYTE4_NORM;
    attributes[2].offset = offsetof(RenderVertex, m_specular);
    attributes[3].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2;
    attributes[3].offset = offsetof(RenderVertex, m_u);

    SDL_GPUColorTargetDescription target = {};
    target.format = COLOR_FORMAT;
    SDL_GPUColorTargetBlendState& blend = target.blend_state;
    blend.enable_blend = state.m_isBlended;
    blend.src_color_blendfactor = GetBlendFactor(state.m_sourceBlend);
    blend.dst_color_blendfactor = GetBlendFactor(state.m_destinationBlend);
    blend.src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ZERO;
    blend.dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
    blend.color_blend_op = blend.alpha_blend_op = SDL_GPU_BLENDOP_ADD;
    // The screen itself has no alpha.
    blend.enable_color_write_mask = true;
    blend.color_write_mask = SDL_GPU_COLORCOMPONENT_R | SDL_GPU_COLORCOMPONENT_G | SDL_GPU_COLORCOMPONENT_B;

    SDL_GPUGraphicsPipelineCreateInfo info = {};
    info.vertex_shader = g_vertexShader;
    info.fragment_shader = g_fragmentShader;
    info.vertex_input_state.vertex_buffer_descriptions = &buffer;
    info.vertex_input_state.num_vertex_buffers = 1;
    info.vertex_input_state.vertex_attributes = attributes;
    info.vertex_input_state.num_vertex_attributes = 4;
    info.primitive_type = state.m_isLines ? SDL_GPU_PRIMITIVETYPE_LINELIST : SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
    // Direct3D leaves out the faces whose corners go round to the left, unless a program says otherwise. This one
    // doesn't.
    info.rasterizer_state.fill_mode = state.m_isWireframe ? SDL_GPU_FILLMODE_LINE : SDL_GPU_FILLMODE_FILL;
    info.rasterizer_state.cull_mode = state.m_isLines ? SDL_GPU_CULLMODE_NONE : SDL_GPU_CULLMODE_BACK;
    info.rasterizer_state.front_face = SDL_GPU_FRONTFACE_CLOCKWISE;
    info.rasterizer_state.enable_depth_clip = true;
    info.multisample_state.sample_count = hasSamples ? SDL_GPU_SAMPLECOUNT_4 : SDL_GPU_SAMPLECOUNT_1;
    info.depth_stencil_state.enable_depth_test = state.m_testsDepth;
    info.depth_stencil_state.enable_depth_write = state.m_testsDepth && state.m_writesDepth;
    info.depth_stencil_state.compare_op = SDL_GPU_COMPAREOP_LESS_OR_EQUAL;
    info.target_info.color_target_descriptions = &target;
    info.target_info.num_color_targets = 1;
    info.target_info.depth_stencil_format = g_depthFormat;
    info.target_info.has_depth_stencil_target = true;
    SDL_GPUGraphicsPipeline* pipeline = SDL_CreateGPUGraphicsPipeline(g_device, &info);
    if (!pipeline)
        Complain("making a pipeline");
    g_pipelines[key] = pipeline;
    return pipeline;
}

static bool UploadVertices(SDL_GPUCommandBuffer* commands)
{
    Uint32 size = g_renderVertices.size() * sizeof(RenderVertex);
    if (!size)
        return true;
    if (size > g_vertexBytes)
    {
        SDL_ReleaseGPUBuffer(g_device, g_vertexBuffer);
        SDL_ReleaseGPUTransferBuffer(g_device, g_vertexTransfer);
        g_vertexBytes = size * 2;
        SDL_GPUBufferCreateInfo buffer = {};
        buffer.usage = SDL_GPU_BUFFERUSAGE_VERTEX;
        buffer.size = g_vertexBytes;
        g_vertexBuffer = SDL_CreateGPUBuffer(g_device, &buffer);
        SDL_GPUTransferBufferCreateInfo transfer = {};
        transfer.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
        transfer.size = g_vertexBytes;
        g_vertexTransfer = SDL_CreateGPUTransferBuffer(g_device, &transfer);
    }
    void* memory =
        g_vertexBuffer && g_vertexTransfer ? SDL_MapGPUTransferBuffer(g_device, g_vertexTransfer, true) : NULL;
    if (!memory)
        return false;
    memcpy(memory, g_renderVertices.data(), size);
    SDL_UnmapGPUTransferBuffer(g_device, g_vertexTransfer);
    SDL_GPUCopyPass* pass = SDL_BeginGPUCopyPass(commands);
    SDL_GPUTransferBufferLocation source = {g_vertexTransfer, 0};
    SDL_GPUBufferRegion place = {g_vertexBuffer, 0, size};
    SDL_UploadToGPUBuffer(pass, &source, &place, true);
    SDL_EndGPUCopyPass(pass);
    return true;
}

static SDL_GPURenderPass* BeginPass(SDL_GPUCommandBuffer* commands, RenderTarget* target, const Command* clear)
{
    SDL_GPUColorTargetInfo color = {};
    color.texture = target->m_color;
    color.load_op =
        target->m_isFresh || (clear && clear->m_clearsColor) ? SDL_GPU_LOADOP_CLEAR : SDL_GPU_LOADOP_LOAD;
    color.store_op = SDL_GPU_STOREOP_STORE;
    if (target->m_samples)
    {
        color.texture = target->m_samples;
        color.resolve_texture = target->m_color;
        color.store_op = SDL_GPU_STOREOP_RESOLVE_AND_STORE;
    }
    color.clear_color.a = 1.0f;
    if (clear && clear->m_clearsColor)
    {
        color.clear_color.r = (clear->m_color >> 16 & 0xff) / 255.0f;
        color.clear_color.g = (clear->m_color >> 8 & 0xff) / 255.0f;
        color.clear_color.b = (clear->m_color & 0xff) / 255.0f;
    }
    SDL_GPUDepthStencilTargetInfo depth = {};
    depth.texture = target->m_depth;
    depth.clear_depth = 1.0f;
    depth.load_op =
        target->m_isFresh || (clear && clear->m_clearsDepth) ? SDL_GPU_LOADOP_CLEAR : SDL_GPU_LOADOP_LOAD;
    depth.store_op = SDL_GPU_STOREOP_STORE;
    depth.stencil_load_op = SDL_GPU_LOADOP_DONT_CARE;
    depth.stencil_store_op = SDL_GPU_STOREOP_DONT_CARE;
    target->m_isFresh = false;
    SDL_GPURenderPass* pass = SDL_BeginGPURenderPass(commands, &color, 1, &depth);
    if (g_vertexBuffer)
    {
        SDL_GPUBufferBinding vertices = {g_vertexBuffer, 0};
        SDL_BindGPUVertexBuffers(pass, 0, &vertices, 1);
    }
    return pass;
}

static void DrawOne(SDL_GPUCommandBuffer* commands, SDL_GPURenderPass* pass, const Command& command)
{
    const RenderState& state = command.m_state;
    SDL_GPUGraphicsPipeline* pipeline = GetPipeline(state, command.m_target->m_samples);
    if (!pipeline)
        return;
    SDL_BindGPUGraphicsPipeline(pass, pipeline);
    RenderTexture* texture = command.m_texture ? command.m_texture : g_white;
    SDL_GPUSampler* sampler = g_samplers[PortGetEnhanced().m_isSharp ? 2 : state.m_isSmooth];
    SDL_GPUTextureSamplerBinding binding = {texture->m_texture, sampler};
    SDL_BindGPUFragmentSamplers(pass, 0, &binding, 1);
    Mix mix = {};
    mix.m_fogColor[0] = (state.m_fogColor >> 16 & 0xff) / 255.0f;
    mix.m_fogColor[1] = (state.m_fogColor >> 8 & 0xff) / 255.0f;
    mix.m_fogColor[2] = (state.m_fogColor & 0xff) / 255.0f;
    mix.m_mode = command.m_texture ? state.m_mode : RENDER_PLAIN;
    mix.m_hasAlpha = texture->m_hasAlpha;
    if (state.m_skipsKey && texture->m_hasKey)
        mix.m_leastAlpha = texture->m_hasAlpha ? 0.002f : 0.5f;
    mix.m_isFogOn = state.m_hasFog;
    SDL_PushGPUFragmentUniformData(commands, 0, &mix, sizeof(mix));
    SDL_DrawGPUPrimitives(pass, command.m_count, 1, command.m_first, 0);
}

static void CopyOne(SDL_GPUCommandBuffer* commands, const Command& command)
{
    SDL_GPUBlitInfo blit = {};
    blit.source.texture = command.m_from->m_color;
    blit.source.x = command.m_part.m_left;
    blit.source.y = command.m_part.m_top;
    blit.source.w = command.m_part.m_width;
    blit.source.h = command.m_part.m_height;
    blit.destination.texture = command.m_target->m_color;
    blit.destination.x = command.m_place.m_left;
    blit.destination.y = command.m_place.m_top;
    blit.destination.w = command.m_place.m_width;
    blit.destination.h = command.m_place.m_height;
    blit.load_op = SDL_GPU_LOADOP_LOAD;
    blit.filter = SDL_GPU_FILTER_NEAREST;
    SDL_BlitGPUTexture(commands, &blit);
}

// Puts all that was drawn in the command buffer.
static void Replay(SDL_GPUCommandBuffer* commands)
{
    if (!UploadVertices(commands))
    {
        Complain("sending the vertices");
        return;
    }
    SDL_GPURenderPass* pass = NULL;
    RenderTarget* target = NULL;
    for (const Command& command : g_renderCommands)
    {
        if (pass && (command.m_type != COMMAND_DRAW || command.m_target != target))
        {
            SDL_EndGPURenderPass(pass);
            pass = NULL;
        }
        if (command.m_type == COMMAND_COPY)
        {
            // A new texture has anything in it until it is cleared.
            for (RenderTarget* used : {command.m_from, command.m_target})
                if (used->m_isFresh)
                    SDL_EndGPURenderPass(BeginPass(commands, used, NULL));
            CopyOne(commands, command);
            continue;
        }
        if (!pass)
        {
            target = command.m_target;
            pass = BeginPass(commands, target, command.m_type == COMMAND_CLEAR ? &command : NULL);
        }
        if (command.m_type == COMMAND_DRAW)
            DrawOne(commands, pass, command);
    }
    if (pass)
        SDL_EndGPURenderPass(pass);
}

static void Finish()
{
    g_renderCommands.clear();
    g_renderVertices.clear();
    DeleteOld();
}

static void Flush()
{
    if (g_renderCommands.empty())
        return;
    SDL_GPUCommandBuffer* commands = SDL_AcquireGPUCommandBuffer(g_device);
    if (commands)
    {
        Replay(commands);
        SDL_SubmitGPUCommandBuffer(commands);
    }
    Finish();
}

void ReshapeTarget(RenderTarget* target, const PictureShape& shape)
{
    Flush();
    ReleasePictures(target);
    CreatePictures(target, shape);
}

bool ReadPixels(RenderTarget* target, uint8_t* pixels)
{
    Flush();
    const PictureShape& shape = target->m_shape;
    SDL_GPUTransferBufferCreateInfo info = {};
    info.usage = SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD;
    info.size = shape.m_width * shape.m_height * 4;
    SDL_GPUTransferBuffer* transfer = SDL_CreateGPUTransferBuffer(g_device, &info);
    SDL_GPUCommandBuffer* commands = transfer ? SDL_AcquireGPUCommandBuffer(g_device) : NULL;
    bool isRead = false;
    if (commands)
    {
        if (target->m_isFresh)
            SDL_EndGPURenderPass(BeginPass(commands, target, NULL));
        SDL_GPUCopyPass* pass = SDL_BeginGPUCopyPass(commands);
        SDL_GPUTextureRegion source = {};
        source.texture = target->m_color;
        source.w = shape.m_width;
        source.h = shape.m_height;
        source.d = 1;
        SDL_GPUTextureTransferInfo place = {};
        place.transfer_buffer = transfer;
        SDL_DownloadFromGPUTexture(pass, &source, &place);
        SDL_EndGPUCopyPass(pass);
        SDL_GPUFence* fence = SDL_SubmitGPUCommandBufferAndAcquireFence(commands);
        if (fence)
        {
            SDL_WaitForGPUFences(g_device, true, &fence, 1);
            SDL_ReleaseGPUFence(g_device, fence);
            if (void* memory = SDL_MapGPUTransferBuffer(g_device, transfer, false))
            {
                memcpy(pixels, memory, info.size);
                SDL_UnmapGPUTransferBuffer(g_device, transfer);
                isRead = true;
            }
        }
    }
    SDL_ReleaseGPUTransferBuffer(g_device, transfer);
    if (!isRead)
        Complain("reading a screen");
    return isRead;
}

void PortWriteTarget(RenderTarget* target, const uint8_t* pixels)
{
    if (!target)
        return;
    Flush();
    PictureShape shape = PortGetPlainShape(target->m_gameWidth, target->m_gameHeight);
    if (!(target->m_shape == shape))
        ReshapeTarget(target, shape);
    if (target->m_isFresh)
    {
        // For the depth, which the pixels don't set.
        if (SDL_GPUCommandBuffer* commands = SDL_AcquireGPUCommandBuffer(g_device))
        {
            SDL_EndGPURenderPass(BeginPass(commands, target, NULL));
            SDL_SubmitGPUCommandBuffer(commands);
        }
    }
    UploadPixels(target->m_color, 0, target->m_gameWidth, target->m_gameHeight, pixels);
}

void PortShowTarget(RenderTarget* target)
{
    if (!target)
        return;
    if (!g_window)
    {
        // No screen sets the pace here. Without waiting, the pictures pile up until the memory is full.
        Flush();
        SDL_WaitForGPUIdle(g_device);
        return;
    }
    SDL_GPUCommandBuffer* commands = SDL_AcquireGPUCommandBuffer(g_device);
    if (!commands)
    {
        Complain("starting a picture");
        Finish();
        return;
    }
    Replay(commands);
    // A minimized window has no picture to copy to.
    SDL_GPUTexture* screen = NULL;
    Uint32 width = 0;
    Uint32 height = 0;
    if (!SDL_WaitAndAcquireGPUSwapchainTexture(commands, g_window, &screen, &width, &height))
        Complain("getting the window's picture");
    else if (screen)
    {
        RenderArea place = PortFitPicture(target->m_shape, width, height);
        SDL_GPUBlitInfo blit = {};
        blit.source.texture = target->m_color;
        blit.source.w = target->m_shape.m_width;
        blit.source.h = target->m_shape.m_height;
        blit.destination.texture = screen;
        blit.destination.x = place.m_left;
        blit.destination.y = place.m_top;
        blit.destination.w = place.m_width;
        blit.destination.h = place.m_height;
        blit.load_op = SDL_GPU_LOADOP_CLEAR;
        blit.clear_color.a = 1.0f;
        blit.filter = SDL_GPU_FILTER_LINEAR;
        SDL_BlitGPUTexture(commands, &blit);
    }
    if (!SDL_SubmitGPUCommandBuffer(commands))
        Complain("showing a picture");
    Finish();
}
