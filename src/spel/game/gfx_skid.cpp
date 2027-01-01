// The skid marks of the player's car. Original file: RED\Game\prog\gfx_skid.cpp. The names are ours.
//
// FatalError gets the path and the line of the original source, so they are written out here.
#include "gfx_skid.h"

#include <iostream>

// GLOBAL: SPEL 0x0051f4d9
// _Ios_init

// GLOBAL: SPEL 0x0051f4d8
// _Wios_init

#include "../dxdraw/initlib.h"
#include "../engine/animsys.h"
#include "../engine/d3dev.h"
#include "../engine/math3d.h"
#include "../engine/object.h"
#include "../engine/object3d.h"
#include "../engine/timing.h"
#include "ai.h"
#include "settings.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\gfx_skid.cpp"

const int SKID_MARK_COUNT = 20;
const int VERTEX_COUNT = 100;

struct SkidMark
{
    int m_vertexCount;                      // of each strip
    D3DLVERTEX m_vertices[2][VERTEX_COUNT]; // a strip for each of the wheels 2 and 3
    int m_isUsed;
    int m_life; // in frames
    int m_age;
};

// The place of the picture in the texture.
// GLOBAL: SPEL 0x004e0618
const float SKID_LEFT = 0.453125f;

// GLOBAL: SPEL 0x004e061c
const float SKID_TOP = 0.125f;

// GLOBAL: SPEL 0x004e0620
const float SKID_RIGHT = 0.539063f;

// GLOBAL: SPEL 0x004e0624
const float SKID_BOTTOM = 0.15625f;

// The skid mark that the player is making, or -1.
// GLOBAL: SPEL 0x004f9a94
int g_currentSkidMark = -1;

// GLOBAL: SPEL 0x0051f4e0
SkidMark g_skidMarkTable[SKID_MARK_COUNT];

// GLOBAL: SPEL 0x0053ea20
int g_skidTexture = 0;

// How much the player's car slid at the previous call.
// GLOBAL: SPEL 0x0053ea24
int g_lastSkid = 0;

// FUNCTION: SPEL 0x00431440
int CheckSkidIndex(int index)
{
    if (index < 0 || index >= SKID_MARK_COUNT)
        FatalError("%s (%d) skidmark index incorrect! Index was:%d", SOURCE, 47, index);
    return index;
}

// FUNCTION: SPEL 0x00431470
int CheckSkidVertex(int index)
{
    if (index < 0 || index >= VERTEX_COUNT)
        FatalError("%s (%d) skidmark vertex index incorrect! Index was:%d", SOURCE, 57, index);
    return index;
}

// FUNCTION: SPEL 0x004314a0
int FindFreeSkidMark()
{
    for (int i = 0; i < SKID_MARK_COUNT; i++)
        if (!g_skidMarkTable[CheckSkidIndex(i)].m_isUsed)
            return i;
    return -1;
}

// Puts a vertex on the ground at a wheel.
// FUNCTION: SPEL 0x004314e0
void SetSkidCorner(int object, D3DLVERTEX* vertex, D3DMATRIX* matrix, int wheel, float offset)
{
    Vector3 position = GetSubObjectPosition(object, wheel);
    position.y = 1.0f;
    position += Vector3(1.0f, 0.0f, 0.0f) * offset;
    Vector3 corner;
    TransformPoint(&corner, &position, matrix);
    vertex->x = corner.x;
    vertex->y = corner.y;
    vertex->z = corner.z;
}

// FUNCTION: SPEL 0x00431570
void SetSkidCorners(int object, D3DLVERTEX* left, D3DLVERTEX* right)
{
    D3DMATRIX matrix = g_objectTypes[g_objects[object].m_type].m_matrix;
    SetSkidCorner(object, &left[0], &matrix, 2, 2.0f);
    SetSkidCorner(object, &left[1], &matrix, 2, -2.0f);
    SetSkidCorner(object, &right[0], &matrix, 3, 2.0f);
    SetSkidCorner(object, &right[1], &matrix, 3, -2.0f);
}

// FUNCTION: SPEL 0x00431620
void SetSkidColors(int skid, D3DLVERTEX* left, D3DLVERTEX* right)
{
    int faded = skid - 4;
    if (faded < 0)
        faded = 0;
    int alpha = 200 - faded * 16;
    if (alpha < 0)
        alpha = 0;
    else if (alpha > 255)
        alpha = 255;
    left[1].color = right[0].color = right[1].color = left[0].color = alpha << 24 | 0x404040;
    left[1].specular = right[0].specular = right[1].specular = left[0].specular = 0;
}

// FUNCTION: SPEL 0x00431680
void SetSkidTexture(int index, D3DLVERTEX* left, D3DLVERTEX* right)
{
    if (index % 2)
    {
        left[0].tu = SKID_LEFT;
        left[0].tv = SKID_TOP;
        left[1].tu = SKID_RIGHT;
        left[1].tv = SKID_TOP;
    }
    else
    {
        left[0].tu = SKID_LEFT;
        left[0].tv = SKID_BOTTOM;
        left[1].tu = SKID_RIGHT;
        left[1].tv = SKID_BOTTOM;
    }
    right[0].tu = left[0].tu;
    right[0].tv = left[0].tv;
    right[1].tu = left[1].tu;
    right[1].tv = left[1].tv;
}

// FUNCTION: SPEL 0x00431700
void AddSkidVertices(int skid, D3DLVERTEX* left, D3DLVERTEX* right)
{
    int count = g_skidMarkTable[CheckSkidIndex(skid)].m_vertexCount;
    g_skidMarkTable[CheckSkidIndex(skid)].m_vertices[0][CheckSkidVertex(count)] = left[0];
    g_skidMarkTable[CheckSkidIndex(skid)].m_vertices[0][CheckSkidVertex(count + 1)] = left[1];
    g_skidMarkTable[CheckSkidIndex(skid)].m_vertices[1][CheckSkidVertex(count)] = right[0];
    g_skidMarkTable[CheckSkidIndex(skid)].m_vertices[1][CheckSkidVertex(count + 1)] = right[1];
}

// FUNCTION: SPEL 0x00431800
void StartSkidMark(int index, int object, int skid)
{
    D3DLVERTEX left[2];
    D3DLVERTEX right[2];
    SetSkidCorners(object, left, right);
    SetSkidColors(skid, left, right);
    SetSkidTexture(0, left, right);
    AddSkidVertices(index, left, right);
    g_skidMarkTable[CheckSkidIndex(index)].m_vertexCount = 2;
    int life = (int)(20.0f / g_timing.GetElapsed());
    g_skidMarkTable[CheckSkidIndex(index)].m_life = life;
    g_skidMarkTable[CheckSkidIndex(index)].m_isUsed = 1;
}

// FUNCTION: SPEL 0x004318e0
void ContinueSkidMark(int index, int object, int skid)
{
    D3DLVERTEX left[2];
    D3DLVERTEX right[2];
    if (g_skidMarkTable[CheckSkidIndex(index)].m_vertexCount + 2 < VERTEX_COUNT)
    {
        SetSkidCorners(object, left, right);
        SetSkidColors(skid, left, right);
        SetSkidTexture(0, left, right);
        AddSkidVertices(index, left, right);
        g_skidMarkTable[CheckSkidIndex(index)].m_vertexCount += 2;
    }
}

// A slide starts a new mark, and the next frames of it make that mark longer.
// FUNCTION: SPEL 0x004319a0
void MakeSkidMark(int object, int skid)
{
    if (!g_skidMarks)
        return;
    if (skid >= 4)
    {
        if (g_lastSkid < 4)
        {
            int index = FindFreeSkidMark();
            if (index == -1)
            {
                g_lastSkid = 3;
                return;
            }
            StartSkidMark(index, object, skid);
            g_lastSkid = skid;
            g_currentSkidMark = index;
            return;
        }
        if (g_currentSkidMark == -1)
            FatalError("%s (%d) No current skidmark!", SOURCE, 414);
        if (!g_skidMarkTable[CheckSkidIndex(g_currentSkidMark)].m_isUsed)
        {
            g_currentSkidMark = -1;
            g_lastSkid = 3;
            return;
        }
        ContinueSkidMark(g_currentSkidMark, object, skid);
    }
    g_lastSkid = skid;
}

// FUNCTION: SPEL 0x00431a80
void DeleteSkidMark(int index)
{
    g_skidMarkTable[CheckSkidIndex(index)].m_vertexCount = 0;
    g_skidMarkTable[CheckSkidIndex(index)].m_isUsed = 0;
    g_skidMarkTable[CheckSkidIndex(index)].m_age = 0;
}

// FUNCTION: SPEL 0x00431af0
void ResetSkidMarks()
{
    for (int i = 0; i < SKID_MARK_COUNT; i++)
        DeleteSkidMark(i);
}

// FUNCTION: SPEL 0x00431b10
void InitSkidMarks()
{
    ResetSkidMarks();
    g_skidTexture = g_animSystem.FindTexture("S_SFX.PCX");
}

// FUNCTION: SPEL 0x00431b30
void CloseSkidMarks()
{
}

// FUNCTION: SPEL 0x00431b40
void FadeSkidMark(int index)
{
    if (!g_fadeSkidMarks)
        return;
    int count = g_skidMarkTable[CheckSkidIndex(index)].m_vertexCount;
    D3DLVERTEX* vertices = g_skidMarkTable[CheckSkidIndex(index)].m_vertices[0];
    int left = g_skidMarkTable[CheckSkidIndex(index)].m_life - g_skidMarkTable[CheckSkidIndex(index)].m_age;
    if (left > 0)
    {
        for (int i = 0; i < count; i++)
        {
            unsigned int color = vertices[i].color;
            unsigned int alpha = color >> 24;
            unsigned int step = (255 - alpha) / left;
            if (step <= 0)
                step = 1;
            step += alpha;
            if (step > 255)
                step = 255;
            unsigned int result = color & 0xffffff | step << 24;
            g_skidMarkTable[CheckSkidIndex(index)].m_vertices[0][CheckSkidVertex(i)].color = result;
            g_skidMarkTable[CheckSkidIndex(index)].m_vertices[1][CheckSkidVertex(i)].color = result;
        }
    }
}

// FUNCTION: SPEL 0x00431ca0
void UpdateSkidMarks()
{
    for (int i = 0; i < SKID_MARK_COUNT; i++)
    {
        if (g_skidMarkTable[CheckSkidIndex(i)].m_isUsed)
        {
            g_skidMarkTable[CheckSkidIndex(i)].m_age++;
            if (g_skidMarkTable[CheckSkidIndex(i)].m_age >= g_skidMarkTable[CheckSkidIndex(i)].m_life)
                DeleteSkidMark(i);
            else
                FadeSkidMark(i);
        }
    }
}

// FUNCTION: SPEL 0x00431d40
void DrawSkidMarks()
{
    if (!g_skidMarks)
        return;
    g_materials[g_defaultMaterial]->SetTexture(g_skidTexture);
    g_d3dDevice.SetTexture(g_skidTexture);
    if (!g_isPaletteMode && g_alphaBlending)
    {
        GetDevice()->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, 1);
        GetDevice()->SetRenderState(D3DRENDERSTATE_SRCBLEND, D3DBLEND_INVSRCALPHA);
        GetDevice()->SetRenderState(D3DRENDERSTATE_DESTBLEND, D3DBLEND_SRCALPHA);
    }
    UpdateSkidMarks();
    g_d3dDevice.SetWorld(g_identityMatrix);
    for (int i = 0; i < SKID_MARK_COUNT; i++)
    {
        if (g_skidMarkTable[CheckSkidIndex(i)].m_isUsed && g_skidMarkTable[CheckSkidIndex(i)].m_vertexCount > 2)
        {
            if (GetDevice()->DrawPrimitive(D3DPT_TRIANGLESTRIP, D3DVT_LVERTEX,
                                           g_skidMarkTable[CheckSkidIndex(i)].m_vertices[0],
                                           g_skidMarkTable[CheckSkidIndex(i)].m_vertexCount, D3DDP_WAIT))
                FatalError("%s (%d) DramPrimitive error\n", SOURCE, 667);
            if (GetDevice()->DrawPrimitive(D3DPT_TRIANGLESTRIP, D3DVT_LVERTEX,
                                           g_skidMarkTable[CheckSkidIndex(i)].m_vertices[1],
                                           g_skidMarkTable[CheckSkidIndex(i)].m_vertexCount, D3DDP_WAIT))
                FatalError("%s (%d) DramPrimitive error\n", SOURCE, 673);
        }
    }
    if (!g_isPaletteMode && g_alphaBlending)
        GetDevice()->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, 0);
}

// SYNTHETIC: SPEL 0x00431fd0
// $CRT_CPP_Initializer
