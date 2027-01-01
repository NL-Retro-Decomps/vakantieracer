// The flag that waves in front of the camera at the finish. Original file:
// RED\Game\prog\gfx_flag.cpp; that is a guess for the functions before 0x0042ce70. The names are
// ours.
//
// FatalError gets the path and the line of the original source, so they are written out here.
#include <string> // the original has its start-up function here (0x0042d160)

#include "../dxdraw/initlib.h"
#include "../engine/animsys.h"
#include "../engine/camera.h"
#include "../engine/d3dev.h"
#include "../engine/math3d.h"
#include "../engine/timing.h"
#include "cm_main.h"
#include "gfx_flag.h"
#include "settings.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\gfx_flag.cpp"

const int FLAG_ROWS = 10;
const int FLAG_COLUMNS = 17;

struct FlagStrip
{
    D3DLVERTEX m_vertices[FLAG_COLUMNS * 2]; // triangles
};

struct Flag
{
    int m_texture;
    int m_unk0x04;
    D3DMATRIX m_matrix;
    FlagStrip m_strips[FLAG_ROWS];
    int m_frameCount; // of one wave
    int m_frame;
    int m_isShown;
};

// GLOBAL: SPEL 0x0051a7d8
Flag g_flag;

// FUNCTION: SPEL 0x0042cae0
void ShowFlag(int isShown)
{
    g_flag.m_frameCount = (int)(2.0f / g_timing.GetElapsed());
    if (g_flag.m_frame >= g_flag.m_frameCount)
        g_flag.m_frame = 0;
    g_flag.m_isShown = isShown;
}

inline void SetWave(D3DLVERTEX& vertex, float wave)
{
    int shade = 256 - (int)((wave + 1.0f) * 64.0f);
    if (shade < 128)
        shade = 128;
    else if (shade > 255)
        shade = 255;
    vertex.z = wave + 5.0f;
    vertex.color = RGBA_MAKE(shade, shade, shade, 100);
}

// FUNCTION: SPEL 0x0042cb30
void WaveFlag()
{
    for (int row = 0; row < FLAG_ROWS; row++)
    {
        for (int column = 0; column < FLAG_COLUMNS; column++)
        {
            int phase = 4096 / g_flag.m_frameCount * g_flag.m_frame;
            int index = column * 2;
            float wave = Sine(row * 64 + column * 128 + phase);
            SetWave(g_flag.m_strips[row].m_vertices[index], wave);
            index++;
            wave = Sine(row * 64 + column * 128 + phase + 64);
            SetWave(g_flag.m_strips[row].m_vertices[index], wave);
        }
    }
}

// FUNCTION: SPEL 0x0042cc70
void MoveFlag()
{
    Camera& camera = g_cameras[g_raceCameras.m_numbers[g_cameraKind]];
    g_flag.m_matrix = camera.m_matrix;
    Vector3 position = camera.m_position;
    g_flag.m_matrix._41 = position.x;
    g_flag.m_matrix._42 = position.y;
    g_flag.m_matrix._43 = position.z;
    WaveFlag();
    g_flag.m_frame++;
    if (g_flag.m_frame >= g_flag.m_frameCount)
        g_flag.m_frame = 0;
}

// FUNCTION: SPEL 0x0042cd00
void MakeFlag()
{
    for (int row = 0; row < FLAG_ROWS; row++)
    {
        for (int column = 0; column < FLAG_COLUMNS; column++)
        {
            int index = column * 2;
            Vector3 position;
            position.x = column * 0.625f - 5.0f;
            position.y = row * 0.75f - 3.75f;
            position.z = 5.0f;
            g_flag.m_strips[row].m_vertices[index].x = position.x;
            g_flag.m_strips[row].m_vertices[index].y = position.y;
            g_flag.m_strips[row].m_vertices[index].z = position.z;
            g_flag.m_strips[row].m_vertices[index].color = 0xffffffff;
            g_flag.m_strips[row].m_vertices[index].specular = 0;
            g_flag.m_strips[row].m_vertices[index].tu = (column * 0.06249997f) * (1.0f / 16.0f) + 0.445313f;
            g_flag.m_strips[row].m_vertices[index].tv = 0.046875f - (row * 0.046875f) * (1.0f / 10.0f);
            index++;
            position.y = (row + 1) * 0.75f - 3.75f;
            g_flag.m_strips[row].m_vertices[index].x = position.x;
            g_flag.m_strips[row].m_vertices[index].y = position.y;
            g_flag.m_strips[row].m_vertices[index].z = position.z;
            g_flag.m_strips[row].m_vertices[index].color = 0xffffffff;
            g_flag.m_strips[row].m_vertices[index].specular = 0;
            g_flag.m_strips[row].m_vertices[index].tu = (column * 0.06249997f) * (1.0f / 16.0f) + 0.445313f;
            g_flag.m_strips[row].m_vertices[index].tv = 0.046875f - ((row + 1) * 0.046875f) * (1.0f / 10.0f);
        }
    }
}

// FUNCTION: SPEL 0x0042ce10
void ResetFlag()
{
    g_flag.m_frameCount = (int)(2.0f / g_timing.GetElapsed());
    g_flag.m_frame = 0;
    g_flag.m_isShown = 0;
}

// FUNCTION: SPEL 0x0042ce40
void InitFlag()
{
    MakeFlag();
    ResetFlag();
    g_flag.m_texture = g_animSystem.FindTexture("S_SFX.PCX");
}

// FUNCTION: SPEL 0x0042ce60
void CloseFlag()
{
}

// FUNCTION: SPEL 0x0042ce70
void DrawFlag()
{
    if (!g_finishFlag || !g_flag.m_isShown)
        return;
    g_materials[g_defaultMaterial]->SetTexture(g_flag.m_texture);
    g_d3dDevice.SetTexture(g_flag.m_texture);
    if (!g_isPaletteMode && g_alphaBlending)
    {
        GetDevice()->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, TRUE);
        GetDevice()->SetRenderState(D3DRENDERSTATE_SRCBLEND, D3DBLEND_SRCALPHA);
        GetDevice()->SetRenderState(D3DRENDERSTATE_DESTBLEND, D3DBLEND_INVSRCALPHA);
    }
    if (g_textureFilter == 2 && g_unk0x0054cbc2)
        g_d3dDevice.SetTextureFilter(0);
    MoveFlag();
    g_d3dDevice.SetWorld(g_flag.m_matrix);
    for (int row = 0; row < FLAG_ROWS; row++)
    {
        if (GetDevice()->DrawPrimitive(D3DPT_TRIANGLESTRIP, D3DVT_LVERTEX, g_flag.m_strips[row].m_vertices, FLAG_COLUMNS * 2, D3DDP_WAIT))
            FatalError("%s (%d) DramPrimitive error\n", SOURCE, 361);
    }
    if (!g_isPaletteMode && g_alphaBlending)
        GetDevice()->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, FALSE);
    if (g_textureFilter == 2 && g_unk0x0054cbc2)
        g_d3dDevice.SetTextureFilter(2);
    g_d3dDevice.SetZBuffer(1);
}

// SYNTHETIC: SPEL 0x0042d160
// $CRT_CPP_Initializer
