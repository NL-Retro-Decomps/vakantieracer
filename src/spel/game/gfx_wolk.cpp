// The small clouds that drift away. Original file: RED\Game\prog\gfx_wolk.cpp. The names are ours,
// except init_clouds.
//
// Some values have parentheses or D3DVAL, Direct3D's cast to a float, around them, because the
// compiler only gives the order of instructions of the original with them.
//
// FatalError gets the path and the line of the original source, so they are written out here.
#include <stdlib.h>
#include <string> // the original has its start-up function here (0x00433d00)

#include "../dxdraw/initlib.h"
#include "../engine/animsys.h"
#include "../engine/camera.h"
#include "../engine/d3dev.h"
#include "../engine/timing.h"
#include "cm_main.h"
#include "settings.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\gfx_wolk.cpp"

const int CLOUD_COUNT = 70;
const int VERTEX_COUNT = 6;
const int IMAGE_COUNT = 3;

struct TexturePoint
{
    float m_u;
    float m_v;
};

struct Cloud
{
    D3DMATRIX m_matrix;
    D3DLVERTEX m_vertices[VERTEX_COUNT];
    Vector3 m_speed;
    char m_unk0x10c[0x118 - 0x10c];
    int m_life; // in frames
    int m_age;
    float m_width;
    float m_height;
    int m_isActive;
};

// The places of the three images in the texture. They are all the same.
// GLOBAL: SPEL 0x004f9df0
TexturePoint g_cloudImages[IMAGE_COUNT][VERTEX_COUNT] = {
    {{0.199703f, 0.1634f},
     {0.008f, 0.326801f},
     {0.008f, 0.008f},
     {0.395406f, 0.008f},
     {0.395406f, 0.326801f},
     {0.008f, 0.326801f}},
    {{0.199703f, 0.1634f},
     {0.008f, 0.326801f},
     {0.008f, 0.008f},
     {0.395406f, 0.008f},
     {0.395406f, 0.326801f},
     {0.008f, 0.326801f}},
    {{0.199703f, 0.1634f},
     {0.008f, 0.326801f},
     {0.008f, 0.008f},
     {0.395406f, 0.008f},
     {0.395406f, 0.326801f},
     {0.008f, 0.326801f}}};

// GLOBAL: SPEL 0x00546420
int g_cloudTexture;

// GLOBAL: SPEL 0x00546428
Cloud g_cloudTable[CLOUD_COUNT];

// What a new cloud looks like.
// GLOBAL: SPEL 0x0054b630
Cloud g_defaultCloud;

// GLOBAL: SPEL 0x0054b75c
float g_lastCloudTime;

// FUNCTION: SPEL 0x00432e20
int CheckCloudIndex(int index)
{
    if (index < 0 || index >= CLOUD_COUNT)
        FatalError("%s (%d) Cloud index incorrect! Index was:%d", SOURCE, 83, index);
    return index;
}

// FUNCTION: SPEL 0x00432e50
int CheckCloudVertex(int index)
{
    if (index < 0 || index >= VERTEX_COUNT)
        FatalError("%s (%d) vertex index incorrect! Index was:%d", SOURCE, 93, index);
    return index;
}

// The images are shown in the order 0, 1, 2, 1, 0.
// FUNCTION: SPEL 0x00432e80
void SetCloudImage(int index)
{
    int image = g_cloudTable[CheckCloudIndex(index)].m_age % 5;
    if (image >= 3)
        image = 4 - image;
    if (image < 0)
        image = 0;
    else if (image >= 3)
        image = 2;
    for (int i = 0; i < VERTEX_COUNT; i++)
    {
        g_cloudTable[CheckCloudIndex(index)].m_vertices[CheckCloudVertex(i)].tu = g_cloudImages[image][i].m_u;
        g_cloudTable[CheckCloudIndex(index)].m_vertices[CheckCloudVertex(i)].tv = g_cloudImages[image][i].m_v;
    }
}

// FUNCTION: SPEL 0x00432f30
void GrowCloud(int index)
{
    float width = g_cloudTable[CheckCloudIndex(index)].m_width;
    float height = g_cloudTable[CheckCloudIndex(index)].m_height;
    width += 33.0f / g_cloudTable[CheckCloudIndex(index)].m_life;
    height += 33.0f / g_cloudTable[CheckCloudIndex(index)].m_life;
    float right = D3DVAL(width * 0.5f);
    float left = -right;
    g_cloudTable[CheckCloudIndex(index)].m_vertices[CheckCloudVertex(1)].x = left;
    float top = D3DVAL(height * 0.5f);
    float bottom = -top;
    g_cloudTable[CheckCloudIndex(index)].m_vertices[CheckCloudVertex(1)].y = bottom;
    g_cloudTable[CheckCloudIndex(index)].m_vertices[CheckCloudVertex(2)].x = left;
    g_cloudTable[CheckCloudIndex(index)].m_vertices[CheckCloudVertex(2)].y = top;
    g_cloudTable[CheckCloudIndex(index)].m_vertices[CheckCloudVertex(3)].x = right;
    g_cloudTable[CheckCloudIndex(index)].m_vertices[CheckCloudVertex(3)].y = top;
    g_cloudTable[CheckCloudIndex(index)].m_vertices[CheckCloudVertex(4)].x = right;
    g_cloudTable[CheckCloudIndex(index)].m_vertices[CheckCloudVertex(4)].y = bottom;
    g_cloudTable[CheckCloudIndex(index)].m_vertices[CheckCloudVertex(5)] =
        g_cloudTable[CheckCloudIndex(index)].m_vertices[CheckCloudVertex(1)];
    g_cloudTable[CheckCloudIndex(index)].m_width = width;
    g_cloudTable[CheckCloudIndex(index)].m_height = height;
}

// FUNCTION: SPEL 0x00433190
void FadeCloud(int index)
{
    unsigned int color = g_cloudTable[CheckCloudIndex(index)].m_vertices[CheckCloudVertex(0)].color;
    unsigned int firstAlpha = g_defaultCloud.m_vertices[0].color >> 24;
    unsigned int step = firstAlpha / g_cloudTable[CheckCloudIndex(index)].m_life;
    if (step <= 0)
        step = 1;
    unsigned int alpha = color >> 24;
    if (alpha)
        alpha -= step;
    color = color & 0xffffff | alpha << 24;
    g_cloudTable[CheckCloudIndex(index)].m_vertices[CheckCloudVertex(0)].color = color;
}

// Moves the cloud, and turns it to the camera.
// FUNCTION: SPEL 0x00433230
void MoveCloud(int index)
{
    SetCloudImage(index);
    GrowCloud(index);
    FadeCloud(index);
    Vector3 speed = g_cloudTable[CheckCloudIndex(index)].m_speed;
    g_cloudTable[CheckCloudIndex(index)].m_speed *= 0.9f;
    Vector3 position;
    position.x = speed.x + g_cloudTable[CheckCloudIndex(index)].m_matrix._41;
    position.y = speed.y + g_cloudTable[CheckCloudIndex(index)].m_matrix._42;
    position.z = speed.z + g_cloudTable[CheckCloudIndex(index)].m_matrix._43;
    g_cloudTable[CheckCloudIndex(index)].m_matrix = g_cameras[g_raceCameras.m_numbers[g_cameraKind]].m_matrix;
    g_cloudTable[CheckCloudIndex(index)].m_matrix._41 = position.x;
    g_cloudTable[CheckCloudIndex(index)].m_matrix._42 = position.y;
    g_cloudTable[CheckCloudIndex(index)].m_matrix._43 = position.z;
}

// FUNCTION: SPEL 0x004333b0
int FindFreeCloud()
{
    for (int i = 0; i < CLOUD_COUNT; i++)
        if (!g_cloudTable[CheckCloudIndex(i)].m_isActive)
            return i;
    return -1;
}

// FUNCTION: SPEL 0x004333e0
void StartCloud(int index, Vector3 position, Vector3 speed)
{
    D3DMATRIX matrix = g_cameras[g_raceCameras.m_numbers[g_cameraKind]].m_matrix;
    matrix._41 = position.x;
    matrix._42 = position.y;
    matrix._43 = position.z;
    g_cloudTable[CheckCloudIndex(index)].m_matrix = matrix;
    g_cloudTable[CheckCloudIndex(index)].m_isActive = 1;
    g_cloudTable[CheckCloudIndex(index)].m_life = 4.0f / g_timing.GetUnk0x0c();
    g_cloudTable[CheckCloudIndex(index)].m_age = rand() % 3;
    float x = ((rand() / 32767.0f * 0.25f + 0.75f) * speed.x);
    float z = D3DVAL((rand() / 32767.0f * 0.25f + 0.75f) * speed.z);
    float y = rand() % 35 + 9.0f;
    g_cloudTable[CheckCloudIndex(index)].m_speed = Vector3(x, y / g_cloudTable[CheckCloudIndex(index)].m_life, z);
    g_cloudTable[CheckCloudIndex(index)].m_width = 3.0f;
    g_cloudTable[CheckCloudIndex(index)].m_height = 3.0f;
    g_cloudTable[CheckCloudIndex(index)].m_vertices[CheckCloudVertex(0)].color = g_defaultCloud.m_vertices[0].color;
}

// At most ten times in a second.
// FUNCTION: SPEL 0x004335e0
int IsCloudTime()
{
    if (g_timing.GetUnk0x08() - g_lastCloudTime < 0.1f)
        return 0;
    g_lastCloudTime = g_timing.GetUnk0x08();
    return 1;
}

void MakeClouds(Vector3 position, Vector3 speed);

// FUNCTION: SPEL 0x00433620
void MakeCloud(Vector3 position, Vector3 speed)
{
    if (IsCloudTime())
        MakeClouds(position, speed);
}

// FUNCTION: SPEL 0x00433670
void MakeTwoClouds(Vector3 first, Vector3 second, Vector3 speed)
{
    if (IsCloudTime())
    {
        MakeClouds(first, speed);
        MakeClouds(second, speed);
    }
}

// Makes one cloud, in a loop as in the original, but not when there are fewer than twelve frames in
// a second.
// FUNCTION: SPEL 0x004336f0
void MakeClouds(Vector3 position, Vector3 speed)
{
    if (!g_clouds)
        return;
    if (1.0f / g_timing.GetUnk0x0c() < 12.0f)
        return;
    for (int i = 0; i < 1; i++)
    {
        int index = FindFreeCloud();
        if (index == -1)
            return;
        StartCloud(index, position, speed);
    }
}

// A square with a point in the middle, for a fan.
// FUNCTION: SPEL 0x00433770
void InitDefaultCloud()
{
    g_defaultCloud.m_vertices[0].x = 0.0f;
    g_defaultCloud.m_vertices[0].y = 0.0f;
    g_defaultCloud.m_vertices[0].z = 0.0f;
    g_defaultCloud.m_vertices[0].color = 0x80a0a0c8;
    g_defaultCloud.m_vertices[0].specular = 0;

    g_defaultCloud.m_vertices[1].x = -1.5f;
    g_defaultCloud.m_vertices[1].y = -1.5f;
    g_defaultCloud.m_vertices[1].z = 0.0f;
    g_defaultCloud.m_vertices[1].color = 0x10646464;
    g_defaultCloud.m_vertices[1].specular = 0;

    g_defaultCloud.m_vertices[2].x = -1.5f;
    g_defaultCloud.m_vertices[2].y = 1.5f;
    g_defaultCloud.m_vertices[2].z = 0.0f;
    g_defaultCloud.m_vertices[2].color = 0x10646464;
    g_defaultCloud.m_vertices[2].specular = 0;

    g_defaultCloud.m_vertices[3].x = 1.5f;
    g_defaultCloud.m_vertices[3].y = 1.5f;
    g_defaultCloud.m_vertices[3].z = 0.0f;
    g_defaultCloud.m_vertices[3].color = 0x10646464;
    g_defaultCloud.m_vertices[3].specular = 0;

    g_defaultCloud.m_vertices[4].x = 1.5f;
    g_defaultCloud.m_vertices[4].y = -1.5f;
    g_defaultCloud.m_vertices[4].z = 0.0f;
    g_defaultCloud.m_vertices[4].color = 0x10646464;
    g_defaultCloud.m_vertices[4].specular = 0;

    g_defaultCloud.m_vertices[5] = g_defaultCloud.m_vertices[1];
}

// FUNCTION: SPEL 0x00433850
void ResetClouds()
{
    for (int i = 0; i < CLOUD_COUNT; i++)
    {
        for (int j = 0; j < VERTEX_COUNT; j++)
            g_cloudTable[CheckCloudIndex(i)].m_vertices[CheckCloudVertex(j)] = g_defaultCloud.m_vertices[j];
        g_cloudTable[CheckCloudIndex(i)].m_isActive = 0;
    }
}

// FUNCTION: SPEL 0x004338d0
int HasCloudBlends()
{
    if (g_sourceBlends & D3DPBLENDCAPS_SRCALPHA && g_destinationBlends & D3DPBLENDCAPS_ONE && g_alphaBlending)
        return 1;
    return 0;
}

// FUNCTION: SPEL 0x00433900
void init_clouds()
{
    Log("Entry init_clouds\n");
    if (g_isHighColor && !HasCloudBlends())
    {
        Log("Clouds disabled: Hardware doesn't support used alpha modes\n");
        g_clouds = 0;
        return;
    }
    InitDefaultCloud();
    ResetClouds();
    g_cloudTexture = g_animSystem.FindTexture("S_SFX.PCX");
    g_lastCloudTime = g_timing.GetUnk0x08();
}

// FUNCTION: SPEL 0x00433970
void CloseClouds()
{
}

// For qsort: the cloud that is the farthest from the camera comes first.
// FUNCTION: SPEL 0x00433980
int CompareClouds(const void* first, const void* second)
{
    Vector3 camera = g_cameras[g_raceCameras.m_numbers[g_cameraKind]].m_position;
    const Cloud* cloud = (const Cloud*)first;
    float x = cloud->m_matrix._41 - camera.x;
    float z = cloud->m_matrix._43 - camera.z;
    float firstDistance = x * x + z * z;
    cloud = (const Cloud*)second;
    x = cloud->m_matrix._41 - camera.x;
    z = cloud->m_matrix._43 - camera.z;
    float secondDistance = x * x + z * z;
    if (firstDistance < secondDistance)
        return 1;
    if (firstDistance == secondDistance)
        return 0;
    return -1;
}

// FUNCTION: SPEL 0x00433a30
void DeleteClouds()
{
    for (int i = 0; i < CLOUD_COUNT; i++)
        g_cloudTable[CheckCloudIndex(i)].m_isActive = 0;
}

// Not when there are fewer than ten frames in a second.
// FUNCTION: SPEL 0x00433a60
void DrawClouds()
{
    if (!g_clouds)
        return;
    if (1.0f / g_timing.GetUnk0x0c() < 10.0f)
    {
        DeleteClouds();
        return;
    }
    g_materials[g_defaultMaterial]->SetTexture(g_cloudTexture);
    g_d3dDevice.SetTexture(g_cloudTexture);
    if (g_isHighColor && g_alphaBlending)
    {
        g_d3dDevice.m_device->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, 1);
        g_d3dDevice.m_device->SetRenderState(D3DRENDERSTATE_SRCBLEND, D3DBLEND_SRCALPHA);
        g_d3dDevice.m_device->SetRenderState(D3DRENDERSTATE_DESTBLEND, D3DBLEND_ONE);
    }
    int i;
    for (i = 0; i < CLOUD_COUNT; i++)
        if (g_cloudTable[CheckCloudIndex(i)].m_isActive)
            MoveCloud(i);
    qsort(g_cloudTable, CLOUD_COUNT, sizeof(Cloud), CompareClouds);
    for (i = 0; i < CLOUD_COUNT; i++)
    {
        if (g_cloudTable[CheckCloudIndex(i)].m_isActive)
        {
            g_d3dDevice.SetWorld(g_cloudTable[CheckCloudIndex(i)].m_matrix);
            if (GetDevice()->DrawPrimitive(D3DPT_TRIANGLEFAN, D3DVT_LVERTEX,
                                           g_cloudTable[CheckCloudIndex(i)].m_vertices, VERTEX_COUNT, D3DDP_WAIT))
                FatalError("%s (%d) DramPrimitive error\n", SOURCE, 749);
            if (++g_cloudTable[CheckCloudIndex(i)].m_age >= g_cloudTable[CheckCloudIndex(i)].m_life)
                g_cloudTable[CheckCloudIndex(i)].m_isActive = 0;
        }
    }
    if (g_isHighColor && g_alphaBlending)
        g_d3dDevice.m_device->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, 0);
}

// SYNTHETIC: SPEL 0x00433d00
// $CRT_CPP_Initializer
