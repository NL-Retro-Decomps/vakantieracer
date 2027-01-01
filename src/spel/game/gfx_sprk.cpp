// The sparks when the player's car hits something. Original file: RED\Game\prog\gfx_sprk.cpp. The
// names are ours, except init_sparks.
//
// D3DVAL, Direct3D's cast to a float, stands around some values, because the compiler only gives the
// order of instructions of the original with it. The brackets around GetElapsed in MakeSpark are there for
// the same reason.
//
// FatalError gets the path and the line of the original source, so they are written out here.
#include <stdlib.h>
#include <string> // the original has its start-up function here (0x00432d90)

#include "../dxdraw/initlib.h"
#include "../engine/animsys.h"
#include "../engine/camera.h"
#include "../engine/d3dev.h"
#include "../engine/math3d.h"
#include "../engine/timing.h"
#include "cm_main.h"
#include "plr_car.h"
#include "settings.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\gfx_sprk.cpp"

const int SPARK_COUNT = 100;
const int VERTEX_COUNT = 6;

struct Spark
{
    D3DMATRIX m_matrix;
    D3DLVERTEX m_vertices[VERTEX_COUNT];
    Vector3 m_speed;
    Vector3 m_unk0x10c;
    char m_unk0x118[0x124 - 0x118];
    int m_age; // in frames
    float m_height;
    int m_life;
    int m_isActive;
};

// GLOBAL: SPEL 0x0053ea90
int g_sparkTexture;

// GLOBAL: SPEL 0x0053ea98
Spark g_sparks[SPARK_COUNT];

// What a new spark looks like.
// GLOBAL: SPEL 0x005462e8
Spark g_defaultSpark;

// FUNCTION: SPEL 0x00432430
int CheckSparkIndex(int index)
{
    if (index < 0 || index >= SPARK_COUNT)
        FatalError("%s (%d) Spark index incorrect! Index was:%d", SOURCE, 41, index);
    return index;
}

// FUNCTION: SPEL 0x00432460
int CheckSparkVertex(int index)
{
    if (index < 0 || index >= VERTEX_COUNT)
        FatalError("%s (%d) vertex index incorrect! Index was:%d", SOURCE, 51, index);
    return index;
}

// Turns the spark to the camera.
// FUNCTION: SPEL 0x00432490
void MoveSpark(int index)
{
    D3DMATRIX matrix = g_sparks[CheckSparkIndex(index)].m_matrix;
    Vector3 position(matrix._41, matrix._42, matrix._43);
    Vector3 speed = g_sparks[CheckSparkIndex(index)].m_speed;
    Vector3 unused = g_sparks[CheckSparkIndex(index)].m_unk0x10c;
    matrix = g_cameras[g_raceCameras.m_numbers[g_cameraKind]].m_matrix;
    matrix._41 = position.x + speed.x;
    matrix._42 = position.y + speed.y;
    matrix._43 = position.z + speed.z;
    int angle = 2048 / g_sparks[CheckSparkIndex(index)].m_life * g_sparks[CheckSparkIndex(index)].m_age;
    float height = D3DVAL(g_cosines[(angle + 300) & g_sineMask] * g_sparks[CheckSparkIndex(index)].m_height);
    matrix._42 += height;
    g_sparks[CheckSparkIndex(index)].m_matrix = matrix;
}

// FUNCTION: SPEL 0x004325f0
int FindFreeSpark()
{
    for (int i = 0; i < SPARK_COUNT; i++)
        if (!g_sparks[CheckSparkIndex(i)].m_isActive)
            return i;
    return -1;
}

// From 0 to 1.
inline float GetRandomPart()
{
    return D3DVAL(rand() / 32767.0f);
}

// Half to one and a half times the speed.
inline float VarySpeed(float speed)
{
    return speed * (GetRandomPart() + 0.5f);
}

// FUNCTION: SPEL 0x00432620
void MakeSpark(int index, Vector3 position, Vector3 speed)
{
    D3DMATRIX matrix = g_identityMatrix;
    matrix._41 = rand() % 10 * 0.5f + position.x - 2.5f;
    matrix._42 = rand() % 10 * 0.5f + position.y - 2.5f;
    matrix._43 = rand() % 10 * 0.5f + position.z - 2.5f;
    g_sparks[CheckSparkIndex(index)].m_matrix = matrix;
    g_sparks[CheckSparkIndex(index)].m_isActive = 1;
    g_sparks[CheckSparkIndex(index)].m_life = 2.5f / (g_timing.GetElapsed());

    speed *= D3DVAL(g_unk0x0054cffc * 3.0f);
    Vector3 start;
    start.x = VarySpeed(speed.x);
    start.y = 0.0f;
    start.z = VarySpeed(speed.z);
    g_sparks[CheckSparkIndex(index)].m_speed = start;
    float life = g_sparks[CheckSparkIndex(index)].m_life;
    g_sparks[CheckSparkIndex(index)].m_speed /= life;

    g_sparks[CheckSparkIndex(index)].m_unk0x10c =
        Vector3(rand() % 500 - 250.0f, rand() % 500 - 250.0f, rand() % 500 - 250.0f);
    g_sparks[CheckSparkIndex(index)].m_age = 0;
    g_sparks[CheckSparkIndex(index)].m_height = (rand() % 50 + g_unk0x0054cffc - 25) * 0.02f + 1.5f;
    if (g_sparks[CheckSparkIndex(index)].m_height < 1.5f)
        g_sparks[CheckSparkIndex(index)].m_height = 1.5f;
    if (g_sparks[CheckSparkIndex(index)].m_height > 2.3f)
        g_sparks[CheckSparkIndex(index)].m_height = 2.3f;
}

// FUNCTION: SPEL 0x004329a0
void MakeSparks(Vector3 position, Vector3 speed)
{
    int count = g_unk0x0054cffc / 10 + 5;
    if (count > 25)
        count = 25;
    for (int i = 0; i < count; i++)
    {
        int index = FindFreeSpark();
        if (index == -1)
            break;
        MakeSpark(index, position, speed);
    }
}

// Two triangles that make a square.
// FUNCTION: SPEL 0x00432a20
void InitDefaultSpark()
{
    g_defaultSpark.m_vertices[0].x = -0.225f;
    g_defaultSpark.m_vertices[0].z = 0.0f;
    g_defaultSpark.m_vertices[0].y = -0.225f;
    g_defaultSpark.m_vertices[0].color = 0xffffff;
    g_defaultSpark.m_vertices[0].specular = 0;
    g_defaultSpark.m_vertices[0].tu = 0.806846f;
    g_defaultSpark.m_vertices[0].tv = 0.185014f;

    g_defaultSpark.m_vertices[1].x = 0.0f;
    g_defaultSpark.m_vertices[1].z = 0.0f;
    g_defaultSpark.m_vertices[1].y = 0.225f;
    g_defaultSpark.m_vertices[1].color = 0xffffff;
    g_defaultSpark.m_vertices[1].specular = 0;
    g_defaultSpark.m_vertices[1].tu = 0.806846f;
    g_defaultSpark.m_vertices[1].tv = 0.0f;

    g_defaultSpark.m_vertices[2].x = 0.225f;
    g_defaultSpark.m_vertices[2].z = 0.0f;
    g_defaultSpark.m_vertices[2].y = -0.225f;
    g_defaultSpark.m_vertices[2].color = 0xffffff;
    g_defaultSpark.m_vertices[2].specular = 0;
    g_defaultSpark.m_vertices[2].tu = 0.99186f;
    g_defaultSpark.m_vertices[2].tv = 0.0f;

    g_defaultSpark.m_vertices[3] = g_defaultSpark.m_vertices[2];
    g_defaultSpark.m_vertices[4] = g_defaultSpark.m_vertices[1];
    g_defaultSpark.m_vertices[5] = g_defaultSpark.m_vertices[0];
}

// FUNCTION: SPEL 0x00432b00
void ResetSparks()
{
    for (int i = 0; i < SPARK_COUNT; i++)
    {
        for (int j = 0; j < VERTEX_COUNT; j++)
            g_sparks[CheckSparkIndex(i)].m_vertices[CheckSparkVertex(j)] = g_defaultSpark.m_vertices[j];
        g_sparks[CheckSparkIndex(i)].m_isActive = 0;
    }
}

// FUNCTION: SPEL 0x00432b80
void init_sparks()
{
    InitDefaultSpark();
    ResetSparks();
    g_sparkTexture = g_animSystem.FindTexture("S_SFX.PCX");
}

// FUNCTION: SPEL 0x00432ba0
void DeleteSparks()
{
}

// Nothing calls it, and nothing calls the function of plr_main.cpp that makes the sparks.
// FUNCTION: SPEL 0x00432bb0
void DrawSparks()
{
    if (g_unk0x0054cbc2)
    {
        g_materials[g_defaultMaterial]->SetTexture(g_sparkTexture);
        g_d3dDevice.SetTexture(g_sparkTexture);
    }
    for (int i = 0; i < SPARK_COUNT; i++)
    {
        if (g_sparks[CheckSparkIndex(i)].m_isActive)
        {
            MoveSpark(i);
            g_d3dDevice.SetWorld(g_sparks[CheckSparkIndex(i)].m_matrix);
            if (GetDevice()->DrawPrimitive(D3DPT_TRIANGLELIST, D3DVT_LVERTEX, g_sparks[CheckSparkIndex(i)].m_vertices,
                                        VERTEX_COUNT, D3DDP_WAIT))
                FatalError("%s (%d) DramPrimitive error\n", SOURCE, 376);
            if (++g_sparks[CheckSparkIndex(i)].m_age >= g_sparks[CheckSparkIndex(i)].m_life)
                g_sparks[CheckSparkIndex(i)].m_isActive = 0;
        }
    }
}

// SYNTHETIC: SPEL 0x00432d90
// $CRT_CPP_Initializer
