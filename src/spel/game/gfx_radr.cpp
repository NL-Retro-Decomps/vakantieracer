// The radar: a map of the road with the cars on it. Original file: RED\Game\prog\gfx_radr.cpp. The names
// are ours. Parentheses and D3DVAL, Direct3D's cast to a float, stand around single values where the
// compiler only gives the instructions of the original with them.
//
// FatalError gets the path and the line of the original source, so they are written out here.
#include <iostream>

// GLOBAL: SPEL 0x0051f3a9
// _Ios_init

// GLOBAL: SPEL 0x0051f3a8
// _Wios_init

#include "gfx_radr.h"

#include "../dxdraw/initlib.h"
#include "../dxdraw/pformat.h"
#include "../dxdraw/surface.h"
#include "../engine/animsys.h"
#include "../engine/d3dev.h"
#include "../engine/mesh.h"
#include "../engine/mesh_list.h"
#include "../engine/object.h"
#include "../engine/rd_main.h"
#include "../engine/waypoint.h"
#include "ai.h"
#include "plr_car.h"
#include "settings.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\gfx_radr.cpp"

// GLOBAL: SPEL 0x0051f3b0
Radar g_radarPicture;

// SYNTHETIC: SPEL 0x0042f890
// $CRT_CPP_Initializer

// FUNCTION: SPEL 0x0042e610
RadarBox::RadarBox()
{
    m_isSet = false;
}

// FUNCTION: SPEL 0x0042e620
RadarBox::RadarBox(float left, float top, float right, float bottom)
{
    m_left = left;
    m_top = top;
    m_right = right;
    m_bottom = bottom;
    m_isSet = true;
}

// FUNCTION: SPEL 0x0042e650
bool RadarBox::Contains(float x, float y)
{
    if (x >= m_left && x <= m_right && y >= m_top && y <= m_bottom)
        return true;
    return false;
}

// FUNCTION: SPEL 0x0042e6a0
Radar::Radar()
{
    m_isCreated = 0;
}

// FUNCTION: SPEL 0x0042e710
void Radar::SetVertices()
{
    m_vertices[0].sx = m_place.GetLeft();
    m_vertices[0].sy = m_place.GetTop();
    m_vertices[0].sz = 0.0f;
    m_vertices[0].rhw = 1.0f;
    m_vertices[0].color = 0x80ffffff;
    m_vertices[0].specular = 0xff000000;
    m_vertices[0].tu = (g_textures[m_background].m_left);
    m_vertices[0].tv = (g_textures[m_background].m_top);

    m_vertices[1].sx = m_place.GetRight();
    m_vertices[1].sy = m_place.GetTop();
    m_vertices[1].sz = 0.0f;
    m_vertices[1].rhw = 1.0f;
    m_vertices[1].color = 0x80ffffff;
    m_vertices[1].specular = 0xff000000;
    m_vertices[1].tu = (g_textures[m_background].m_right);
    m_vertices[1].tv = (g_textures[m_background].m_top);

    m_vertices[2].sx = m_place.GetRight();
    m_vertices[2].sy = m_place.GetBottom();
    m_vertices[2].sz = 0.0f;
    m_vertices[2].rhw = 1.0f;
    m_vertices[2].color = 0x80ffffff;
    m_vertices[2].specular = 0xff000000;
    m_vertices[2].tu = (g_textures[m_background].m_right);
    m_vertices[2].tv = (g_textures[m_background].m_bottom);

    m_vertices[3].sx = m_place.GetLeft();
    m_vertices[3].sy = m_place.GetBottom();
    m_vertices[3].sz = 0.0f;
    m_vertices[3].rhw = 1.0f;
    m_vertices[3].color = 0x80ffffff;
    m_vertices[3].specular = 0xff000000;
    m_vertices[3].tu = (g_textures[m_background].m_left);
    m_vertices[3].tv = (g_textures[m_background].m_bottom);
}

// The box around the road, made square.
// FUNCTION: SPEL 0x0042e820
void Radar::CalcRoadBox()
{
    m_road = RadarBox(1000000.0f, 1000000.0f, -1000000.0f, -1000000.0f);
    int count = g_road.m_chunks.m_count;
    for (int i = 0; i < count; i++)
    {
        Vector3 position = g_chunks[i].m_position;
        if (m_road.GetLeft() > position.x)
            m_road.SetLeft(D3DVAL(position.x));
        if (m_road.GetRight() < position.x)
            m_road.SetRight(D3DVAL(position.x));
        if (m_road.GetTop() > position.z)
            m_road.SetTop(D3DVAL(position.z));
        if (m_road.GetBottom() < position.z)
            m_road.SetBottom(D3DVAL(position.z));
    }
    if (m_road.GetWidth() > m_road.GetHeight())
    {
        int margin = (m_road.GetWidth() - m_road.GetHeight()) * 0.5f;
        m_road.SetTop(m_road.GetTop() - margin);
        m_road.SetBottom(m_road.GetBottom() + margin);
    }
    else
    {
        int margin = (m_road.GetHeight() - m_road.GetWidth()) * 0.5f;
        m_road.SetLeft(m_road.GetLeft() - margin);
        m_road.SetRight(m_road.GetRight() + margin);
    }
    m_roadCenter.x = m_road.GetWidth() * 0.5f + m_road.GetLeft();
    m_roadCenter.y = 0.0f;
    m_roadCenter.z = m_road.GetHeight() * 0.5f + m_road.GetTop();
}

// FUNCTION: SPEL 0x0042e9e0
void Radar::Clear()
{
    if (m_isHighResolution)
    {
        IDirectDrawSurface* surface = g_textures[m_texture].m_memorySurface;
        ClearSurface(surface, ConvertColor(254, 8));
    }
}

// Where a place on the road is in the picture.
// FUNCTION: SPEL 0x0042ea20
Vector3 Radar::GetPoint(const Vector3& position)
{
    float scale = (m_road.m_right - m_road.m_left) / (m_width - 10);
    Vector3 point = position - m_roadCenter;
    point.z = -point.z;
    point /= scale;
    point += m_center;
    return point;
}

// FUNCTION: SPEL 0x0042eaf0
void Radar::DrawDot(int x, int y, unsigned char* pixels, int pitch, int color, int)
{
    int size = g_textures[0].m_height * pitch + g_textures[0].m_width;
    for (int i = -5; i < 5; i++)
    {
        for (int j = -5; j < 5; j++)
        {
            int offset = (y + j) * pitch + i + x;
            if (offset >= 0 && offset < size)
                pixels[offset] = color;
        }
    }
}

// FUNCTION: SPEL 0x0042eb50
void Radar::DrawDot(int x, int y, unsigned short* pixels, int pitch, int color, int borderColor)
{
    int size = g_textures[m_texture].m_height * (pitch >> 1) + g_textures[m_texture].m_width;
    int i;
    int j;
    for (i = -4; i < 4; i++)
    {
        for (j = -4; j < 4; j++)
        {
            int offset = (y + j) * (pitch >> 1) + i + x;
            if (offset >= 0 && offset < size && pixels[offset] != color)
                pixels[offset] = borderColor;
        }
    }
    for (i = -2; i < 2; i++)
    {
        for (j = -2; j < 2; j++)
        {
            int offset = (y + j) * (pitch >> 1) + i + x;
            if (offset >= 0 && offset < size)
                pixels[offset] = color;
        }
    }
}

// FUNCTION: SPEL 0x0042ec20
void Radar::DrawDot(int x, int y, void* pixels, int pitch)
{
    int color = ConvertColor(13, 8);
    int borderColor = ConvertColor(0, 8);
    if (m_isHighResolution)
        DrawDot(x, y, (unsigned short*)pixels, pitch, color, borderColor);
    else
        DrawDot(x, y, (unsigned char*)pixels, pitch, color, borderColor);
}

// FUNCTION: SPEL 0x0042ec90
void Radar::DrawRoad()
{
    int pitch;
    IDirectDrawSurface* surface = g_textures[m_texture].m_memorySurface;
    void* pixels = LockSurface(surface, &pitch);
    if (!m_road.m_isSet)
        FatalError("%s (%d) Road bounding box not initted!", SOURCE, 301);
    int count = g_road.m_chunks.m_count;
    for (int i = 0; i < count; i++)
    {
        Vector3 position = g_chunks[i].m_position;
        Vector3 point = GetPoint(position);
        DrawDot((int)point.x, (int)point.z, pixels, pitch);
    }
    UnlockSurface(surface, pixels);
}

// FUNCTION: SPEL 0x0042ed70
void Radar::DrawMap()
{
    SetVertices();
    CalcRoadBox();
    Clear();
    DrawRoad();
    ReloadTexture(m_texture);
}

// The road is drawn in texture 0, not in the one of the picture.
// FUNCTION: SPEL 0x0042eda0
void Radar::InitLowResolution()
{
    m_background = g_animSystem.FindTexture("loradar.pcx");
    m_texture = 0;
    m_place = RadarBox(15.0f, g_screenHeight - 55, 55.0f, g_screenHeight - 15);
    m_width = (g_textures[m_background].m_right - g_textures[m_background].m_left) *
              g_textures[0].m_width;
    m_height = (g_textures[m_background].m_bottom - g_textures[m_background].m_top) *
               g_textures[0].m_height;
    m_left = (g_textures[m_background].m_left) * g_textures[0].m_width;
    m_top = (g_textures[m_background].m_top) * g_textures[0].m_height;
    m_center = Vector3(D3DVAL((D3DVAL(m_width / 2)) + m_left), 0.0f,
                       D3DVAL((D3DVAL(m_height / 2)) + m_top));
}

// FUNCTION: SPEL 0x0042eef0
void Radar::InitHighResolution()
{
    m_background = g_animSystem.FindTexture("hiradar.pcx");
    m_texture = m_background;
    m_left = m_top = 0;
    float bottom = g_screenHeight - g_screenHeight * 0.0625f;
    float left = g_screenWidth * 0.046875f;
    m_place = RadarBox(left, bottom - g_screenHeight * (1.0f / 6.0f), g_screenWidth * 0.125f + left, bottom);
    m_width = g_textures[m_background].m_width;
    m_height = g_textures[m_background].m_height;
    m_center = Vector3(m_width / 2, 0.0f, m_width / 2); // twice the width, as in the original
}

// FUNCTION: SPEL 0x0042f000
void Radar::Create(int isHighResolution, int showOpponents)
{
    if (isHighResolution)
        InitHighResolution();
    else
        InitLowResolution();
    m_isHighResolution = isHighResolution;
    m_showOpponents = showOpponents;
    DrawMap();
    MakeItems();
    m_isCreated = 1;
}

// FUNCTION: SPEL 0x0042f050
void Radar::MakeItems()
{
    bool isFirst = true;
    if (m_showOpponents)
    {
        for (int i = 0; i < g_opponentCount; i++)
        {
            MakeItem(g_aiRecords[i].m_object, 1, isFirst);
            isFirst = false;
        }
    }
    MakeItem(g_playerObject, 0, true);
}

// FUNCTION: SPEL 0x0042f0c0
void Radar::MakeItem(int object, int kind, bool isFirst)
{
    RadarItem item;
    Vector3 position = g_chunks[g_objects[object].m_chunk].m_position;
    Vector3 point = GetPoint(position);
    point.x -= m_left;
    point.z -= m_top;
    float scale = m_width / m_place.GetWidth();
    point.x /= scale;
    point.z /= scale;
    if (m_isHighResolution)
        item.Create((int)((int)point.x + m_place.GetLeft()), (int)((int)point.z + m_place.GetTop()),
                    (int)(g_screenWidth * 0.0125f), (int)(g_screenHeight * (1.0f / 60.0f)), kind, isFirst);
    else
        item.Create((int)((int)point.x + m_place.GetLeft()), (int)((int)point.z + m_place.GetTop()), 5, 5, kind, isFirst);
    m_items.Add(item);
}

// FUNCTION: SPEL 0x0042f250
void Radar::MoveItem(int object, int index)
{
    Vector3 position = g_chunks[g_objects[object].m_chunk].m_position;
    Vector3 point = GetPoint(position);
    point.x -= m_left;
    point.z -= m_top;
    float scale = m_width / m_place.GetWidth();
    point.x /= scale;
    point.z /= scale;
    m_items[index].SetPosition((int)((int)point.x + m_place.GetLeft()), (int)((int)point.z + m_place.GetTop()));
}

// FUNCTION: SPEL 0x0042f350
void Radar::MoveItems()
{
    int i = 0;
    if (m_showOpponents)
    {
        for (; i < g_opponentCount; i++)
            MoveItem(g_aiRecords[i].m_object, i);
    }
    MoveItem(g_playerObject, i);
}

// FUNCTION: SPEL 0x0042f3a0
void Radar::Draw()
{
    if (!m_isCreated)
        return;
    g_materials[g_defaultMaterial]->SetTexture(m_texture);
    g_d3dDevice.SetTexture(m_texture);
    if (g_isHighColor && g_alphaBlending)
    {
        g_d3dDevice.m_device->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, 1);
        g_d3dDevice.m_device->SetRenderState(D3DRENDERSTATE_SRCBLEND, D3DBLEND_INVSRCALPHA);
        g_d3dDevice.m_device->SetRenderState(D3DRENDERSTATE_DESTBLEND, D3DBLEND_SRCALPHA);
    }
    if (GetDevice()->DrawPrimitive(D3DPT_TRIANGLEFAN, D3DVT_TLVERTEX, m_vertices, RADAR_VERTEX_COUNT, D3DDP_WAIT))
        FatalError("%s(%d) DramPrimitive error\n", SOURCE, 496);
    MoveItems();
    for (int i = 0; i < m_items.Count(); i++)
        m_items[i].Draw();
}

// FUNCTION: SPEL 0x0042f500
void RadarItem::Init(int x, int y, int width, int height, unsigned int color)
{
    m_width = width;
    m_height = height;
    m_vertices[0].sz = 0.0f;
    m_vertices[0].rhw = 1.0f;
    m_vertices[0].color = color;
    m_vertices[0].specular = 0xff000000;

    m_vertices[1].sz = 0.0f;
    m_vertices[1].rhw = 1.0f;
    m_vertices[1].color = color;
    m_vertices[1].specular = 0xff000000;

    m_vertices[2].sz = 0.0f;
    m_vertices[2].rhw = 1.0f;
    m_vertices[2].color = color;
    m_vertices[2].specular = 0xff000000;

    m_vertices[3].sz = 0.0f;
    m_vertices[3].rhw = 1.0f;
    m_vertices[3].color = color;
    m_vertices[3].specular = 0xff000000;
    SetPosition(x, y);
}

// FUNCTION: SPEL 0x0042f570
void RadarItem::SetPosition(int x, int y)
{
    RadarBox box(x - m_width / 2, y - m_height / 2, x + m_width / 2, y + m_height / 2);
    m_vertices[0].sx = box.GetLeft();
    m_vertices[0].sy = box.GetTop();
    m_vertices[1].sx = box.GetRight();
    m_vertices[1].sy = box.GetTop();
    m_vertices[2].sx = box.GetRight();
    m_vertices[2].sy = box.GetBottom();
    m_vertices[3].sx = box.GetLeft();
    m_vertices[3].sy = box.GetBottom();
}

// FUNCTION: SPEL 0x0042f620
void RadarItem::Create(int x, int y, int width, int height, int kind, bool isFirst)
{
    Init(x, y, width, height, 0x80ffffff);
    int list = g_animSystem.Find("RadarItems");
    int mesh = g_meshItems[g_meshLists[list].m_items[kind]].m_mesh;
    m_texture = g_meshItems[g_meshLists[list].m_items[kind]].m_texture;
    int count = g_meshes[mesh].m_vertexCount;
    if (count != RADAR_VERTEX_COUNT)
        FatalError("%s (%d) Number of vertices of radar item object != NR_RADAR_ITEM_VERTICES", SOURCE, 573);
    if (!g_isHighColor && isFirst)
        g_meshes[mesh].MoveToMainTexture(m_texture);
    for (int i = 0; i < count; i++)
    {
        m_vertices[i].tu = g_meshes[mesh].m_vertices[i].tu;
        m_vertices[i].tv = g_meshes[mesh].m_vertices[i].tv;
    }
}

// FUNCTION: SPEL 0x0042f720
void RadarItem::Draw()
{
    if (g_isHighColor)
    {
        g_materials[g_defaultMaterial]->SetTexture(m_texture);
        g_d3dDevice.SetTexture(m_texture);
    }
    else
    {
        g_materials[g_defaultMaterial]->SetTexture(0);
        g_d3dDevice.SetTexture(0);
    }
    if (g_isHighColor && g_alphaBlending)
        g_d3dDevice.m_device->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, 0);
    if (GetDevice()->DrawPrimitive(D3DPT_TRIANGLEFAN, D3DVT_TLVERTEX, m_vertices, RADAR_VERTEX_COUNT, D3DDP_WAIT))
        FatalError("%s(%d) DramPrimitive error\n", SOURCE, 614);
}

// SYNTHETIC: SPEL 0x0042f8c0
// Radar::~Radar

// VTABLE: SPEL 0x004e05f0
// class Container<RadarItem>

// Template code for the items.
// TEMPLATE: SPEL 0x0042f910
// ?Count@?$Container@URadarItem@@@@UAEHXZ

// TEMPLATE: SPEL 0x0042f940
// ?Last@?$Container@URadarItem@@@@UAEAAURadarItem@@XZ

// TEMPLATE: SPEL 0x0042f960
// ?Clear@?$Container@URadarItem@@@@UAEXXZ

// TEMPLATE: SPEL 0x0042f9b0
// ?insert@?$vector@URadarItem@@V?$allocator@URadarItem@@@std@@@std@@QAEXPAURadarItem@@IABU3@@Z
