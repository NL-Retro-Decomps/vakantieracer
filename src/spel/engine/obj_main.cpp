// The objects. Original file: RED\Engine\prog\obj_main.CPP. The names are ours.
#include <windows.h>

#include "../dxdraw/initlib.h"
#include "collision.h"
#include "d3dev.h"
#include "d3dutils.h"
#include "float_to_int.h"
#include "ifc_main.h"
#include "math3d.h"
#include "mesh.h"
#include "mesh_list.h"
#include "motion.h"
#include "obj_dmg.h"
#include "obj_main.h"
#include "obj_mstx_cache.h"
#include "object.h"
#include "object3d.h"
#include "rd_main.h"
#include "texture.h"
#include "timing.h"
#include "waypoint.h"

#define SOURCE "D:\\Work\\RED\\Engine\\prog\\obj_main.CPP"

int SlideAlongRail(int object, float time, Vector3* slideVelocity, float hitPart, int* hit);
void DrawObjectsNormal(int chunk, int range, int unused1, int unused2);
void DrawObjectsTextured(int chunk, int range, int unused1, int unused2);

// A moving object keeps four decimals of its speed.
// GLOBAL: SPEL 0x004e0da4
const float SPEED_STEP = 0.0001f;

// The states for each m_shadeMode.
// GLOBAL: SPEL 0x00506fd8
Blend g_blends[4] = {
    {D3DBLEND_ONE, D3DBLEND_ZERO},
    {D3DBLEND_SRCALPHA, D3DBLEND_INVSRCALPHA},
    {D3DBLEND_ONE, D3DBLEND_INVSRCCOLOR},
    {D3DBLEND_SRCALPHA, D3DBLEND_INVSRCALPHA},
};

// GLOBAL: SPEL 0x00563a58
AlphaObjects g_alphaObjects;

// GLOBAL: SPEL 0x00563d80
// g_objectArray
T_ARRAY<Object> g_objectArray("main_objects", "c_obj_main");

// GLOBAL: SPEL 0x00563dc8
int g_triangleCount;

// GLOBAL: SPEL 0x00563dcc
int g_indexCount;

// How often the objects were moved, and the time of all frames together. Nothing else uses them.
// GLOBAL: SPEL 0x00563dd0
float g_stepCount;

// GLOBAL: SPEL 0x00563dd4
float g_stepTime;

// The original forgets the file and the line that the message asks for.
inline int ObjectType::GetMesh()
{
    switch (m_kind)
    {
    case 1:
        return m_mesh;
    case 2:
        return g_meshItems[g_meshLists[m_list].m_items[m_index]].m_mesh;
    }
    FatalError("(%s):%d Invalid object type.");
    return 0;
}

// The same without the check.
inline int ObjectType::FindMesh()
{
    int mesh;
    switch (m_kind)
    {
    case 1:
        mesh = m_mesh;
        break;
    case 2:
        mesh = g_meshItems[g_meshLists[m_list].m_items[m_index]].m_mesh;
        break;
    }
    return mesh;
}

inline int ObjectType::GetTexture()
{
    switch (m_kind)
    {
    case 1:
        return m_texture;
    case 2:
        return g_meshItems[g_meshLists[m_list].m_items[m_index]].m_texture;
    }
    FatalError("(%s):%d Invalid object type.");
    return 0;
}

inline void CountTrianglesInline(int index)
{
    ObjectType* type = &g_objectTypes[index];
    int mesh = type->m_mesh;
    if (mesh == -1)
        mesh = g_meshItems[g_meshLists[type->m_list].m_items[type->m_index]].m_mesh;
    g_triangleCount += g_meshes[mesh].m_indexCount / 3;
    g_indexCount += g_meshes[mesh].m_indexCount;
}

// The ones that one can see through have to wait.
inline void DrawType(int index)
{
    if (g_objectTypes[index].m_shadeMode)
        g_alphaObjects.Add(index);
    else if (g_objectTypes[index].m_isVisible)
        g_objectTypes[index].Draw();
}

inline int Object::FindSubObject(int index)
{
    if (index >= m_subObjectCount)
        FatalError("%s[%d] : Sub-object not yet initialized (%d)\n", SOURCE, 624, index);
    return m_subObjects[index];
}

inline void Object::SetSubObject(int index, int type)
{
    if (index < 0 || index >= SUB_OBJECT_COUNT)
        FatalError("%s[%d] : illegal sub-object index (%d)\n", SOURCE, 634, index);
    m_subObjects[index] = type;
}

// The start-up functions of the variables above are in one piece, as /Ob2 makes them, but below this line the
// original calls small functions that /Ob2 copies. How the original got both is not known; this pragma is a guess.
#pragma auto_inline(off)

// FUNCTION: SPEL 0x00472c60
void AlphaObjects::Add(int type)
{
    m_types[m_count] = type;
    m_count++;
    if (m_count >= ALPHA_OBJECT_COUNT)
    {
        Log("%s;(%d) num alphaobjects > max = %d", SOURCE, 79, ALPHA_OBJECT_COUNT);
        m_count = ALPHA_OBJECT_COUNT - 1;
    }
}

// FUNCTION: SPEL 0x00472cb0
void AlphaObjects::Draw()
{
    HRESULT error;
    for (int i = 0; i < m_count; i++)
    {
        if (g_objectTypes[m_types[i]].m_shadeMode != 3)
        {
            error = GetDevice()->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, FALSE);
            if (error != 0)
                FatalError(" %s(%d) : *ZBUFFER* error setting render state <%s>\n", SOURCE, 93,
                           GetDirect3DError(error));
        }
        else
        {
            error = GetDevice()->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, TRUE);
            if (error != 0)
                FatalError("%s(%d) : *ZBUFFER* error setting render state <%s>\n", SOURCE, 97, GetDirect3DError(error));
        }
        GetDevice()->SetRenderState(D3DRENDERSTATE_SRCBLEND, g_blends[g_objectTypes[m_types[i]].m_shadeMode].m_source);
        GetDevice()->SetRenderState(D3DRENDERSTATE_DESTBLEND,
                                    g_blends[g_objectTypes[m_types[i]].m_shadeMode].m_destination);
        ObjectType* type = &g_objectTypes[m_types[i]];
        if (type->m_isVisible)
            type->Draw();
    }
    error = GetDevice()->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, TRUE);
    if (error != 0)
        FatalError("%s(%d) : *ZBUFFER* error setting render state <%s>\n", SOURCE, 110, GetDirect3DError(error));
    m_count = 0;
}

// The destructor of g_objectArray, which the compiler calls at the end of the program.
// SYNTHETIC: SPEL 0x00472f60
// $CRT_CPP_Initializer

// FUNCTION: SPEL 0x00472fe0
int GetTriangleCount()
{
    return g_triangleCount;
}

// FUNCTION: SPEL 0x00472ff0
int GetIndexCount()
{
    return g_indexCount;
}

// FUNCTION: SPEL 0x00473000
void CountTriangles(int index)
{
    CountTrianglesInline(index);
}

// FUNCTION: SPEL 0x00473090
void AllocateObjects(int count)
{
    g_objectArray.Allocate(count);
}

// FUNCTION: SPEL 0x004730a0
void DeleteObjects()
{
    g_objectArray.Delete();
}

// FUNCTION: SPEL 0x00473120
int CreateObjectFromList(Vector3 position, Vector3 angle, int list, int item, int (*handler)(int),
                         int (*collisionHandler)(int), int state, int sample)
{
    int index = g_objectArray.New();
    g_objects[index].CreateFromList(index, position, angle, list, item, handler, collisionHandler, state, sample);
    return index;
}

// FUNCTION: SPEL 0x00473240
int CreateObject(Vector3 position, Vector3 angle, int mesh, int texture, int (*handler)(int),
                 int (*collisionHandler)(int), int state, int sample)
{
    int index = g_objectArray.New();
    Log("Adding main object (%d)\n", index);
    Log("\tmesh %d texture %d\n", mesh, texture);
    g_objects[index].Create(index, position, angle, mesh, texture, handler, collisionHandler, state, sample);
    return index;
}

// An object that is too light does not move. The inertia is that of a flat box.
// FUNCTION: SPEL 0x00473370
void SetObjectBody(int index, Vector3 velocity, float turnSpeed, float mass, float restitution, float width,
                   float length)
{
    Log("Init physics for main-object (%d)\n", index);
    Object* object = &g_objects[index];
    object->m_hasBody = 1;
    if (mass < 0.1f)
    {
        object->m_inverseMass = 0.0f;
        object->m_inverseInertia = 0.0f;
    }
    else
    {
        object->m_inverseMass = 1.0f / mass;
        object->m_inverseInertia = 1.0f / ((width * width + length * length) * (mass * (1.0f / 12.0f)));
    }
    if (restitution < 0.0f || restitution > 1.0f)
        FatalError("%s[%d] : Invalid coef. of restitution [%f]\n", SOURCE, 929, restitution);
    object->m_restitution = restitution;
    object->GetVelocity() = velocity;
    object->m_turnSpeed = turnSpeed;
}

// FUNCTION: SPEL 0x00473470
void DeleteObject(int index)
{
    int type = g_objects[index].m_type;
    g_objectArray.Free(index);
    g_objectTypes[type].m_isVisible = 0;
    DeleteObjectType(type);
}

// FUNCTION: SPEL 0x004734b0
// Object::Object

// SYNTHETIC: SPEL 0x004735e0
// Object::~Object

// FUNCTION: SPEL 0x00473620
const std::string& Object::GetName()
{
    return m_name;
}

// FUNCTION: SPEL 0x00473630
void Object::SetName(const std::string& name)
{
    m_name = name;
}

// FUNCTION: SPEL 0x00473760
void Object::Create(int index, Vector3 position, Vector3 angle, int mesh, int texture, int (*handler)(int),
                    int (*collisionHandler)(int), int state, int sample)
{
    m_state = state;
    m_sample = sample;
    m_frameHandler = handler;
    m_collisionHandler = collisionHandler;
    m_flags = 0;
    m_type = CreateMeshType(position, angle, mesh, texture, DoNothing);
    g_objectTypes[m_type].m_object = index;
    g_objectTypes[m_type].m_matrixMode = 2;
    g_objectTypes[m_type].m_isVisible = 1;
    g_objectTypes[m_type].UpdateMatrix();
    int number = g_objectTypes[m_type].FindMesh();
    if (g_damages[number])
    {
        m_originalMesh = number;
        m_damagedMesh = CopyMesh(number);
    }
}

// FUNCTION: SPEL 0x004738d0
void Object::CreateFromList(int index, Vector3 position, Vector3 angle, int list, int item, int (*handler)(int),
                            int (*collisionHandler)(int), int state, int sample)
{
    m_state = state;
    m_sample = sample;
    m_frameHandler = handler;
    m_collisionHandler = collisionHandler;
    m_flags = 0;
    m_type = CreateObjectType(position, angle, list, item, DoNothing);
    g_objectTypes[m_type].m_object = index;
    g_objectTypes[m_type].m_matrixMode = 2;
    g_objectTypes[m_type].m_isVisible = 1;
    g_objectTypes[m_type].UpdateMatrix();
    int number = g_objectTypes[m_type].FindMesh();
    if (g_damages[number])
    {
        m_originalMesh = number;
        m_damagedMesh = CopyMesh(number);
    }
}

// FUNCTION: SPEL 0x00473a40
void Object::SetColor(unsigned int color)
{
    int mesh = g_objectTypes[m_type].GetMesh();
    for (int i = 0; i < g_meshes[mesh].m_vertexCount; i++)
        g_meshes[mesh].m_vertices[i].color = color;
}

// FUNCTION: SPEL 0x00473af0
void Object::SetVertexColor(unsigned int color)
{
    m_color = color;
}

// FUNCTION: SPEL 0x00473b00
unsigned int Object::GetVertexColor()
{
    return m_color;
}

// FUNCTION: SPEL 0x00473b10
void Object::SetSubObjectColor(unsigned int color)
{
    for (int i = 0; i < m_subObjectCount; i++)
    {
        ObjectType* type = &g_objectTypes[m_subObjects[i]];
        int blend = type->m_shadeMode;
        if (blend != 2)
        {
            int mesh = type->FindMesh();
            if (blend != 1)
            {
                for (int j = 0; j < g_meshes[mesh].m_vertexCount; j++)
                    g_meshes[mesh].m_vertices[j].color = color;
            }
        }
    }
}

// The color goes to that of the road under the object, faster when it drives faster.
// FUNCTION: SPEL 0x00473c00
void Object::UpdateColor()
{
    int index, kind, number;
    g_chunks[m_chunk].FindTriangle(g_objectTypes[m_type].m_position, &index, &kind, &number);
    unsigned int road = g_chunks[m_chunk].GetColor(kind, index);
    float red = (float)((m_color >> 16) & 0xff);
    float green = (float)((m_color >> 8) & 0xff);
    float blue = (float)(m_color & 0xff);
    float alpha = (float)(m_color >> 24);
    float speed = (float)fabs(m_speed) * 0.1f + 1.0f;
    float time = g_timing.GetElapsed();
    float part = time * speed;
    red += ((float)((road >> 16) & 0xff) - red) * part;
    green += ((float)((road >> 8) & 0xff) - green) * part;
    blue += ((float)(road & 0xff) - blue) * part;
    m_color = MakeColor(alpha, red, green, blue);
    red += g_addedRed;
    green += g_addedGreen;
    blue += g_addedBlue;
    if (red > 255.0f)
        red = 255.0f;
    if (green > 255.0f)
        green = 255.0f;
    if (blue > 255.0f)
        blue = 255.0f;
    unsigned int color = MakeColor(alpha, red, green, blue);
    int mesh = g_objectTypes[m_type].GetMesh();
    for (int i = 0; i < g_meshes[mesh].m_vertexCount; i++)
        g_meshes[mesh].m_vertices[i].color = color;
    SetSubObjectColor(color);
}

// FUNCTION: SPEL 0x00473ef0
int Object::GetSubObject(int index)
{
    return FindSubObject(index);
}

// FUNCTION: SPEL 0x00473f30
int Object::GetDamageLevelCount()
{
    return g_damages[m_originalMesh]->m_levelCount;
}

// Moves the corners of the object's own mesh to where the damage of a region puts them.
// FUNCTION: SPEL 0x00473f50
void Object::SetDamageMesh(int region, int level)
{
    if (level == -1)
        return;
    if (m_damagedMesh != -1 && m_originalMesh != -1)
    {
        int mesh;
        Log("Checking object type...\n");
        switch (g_objectTypes[m_type].m_kind)
        {
        case 1:
            Log("Standard.\n");
            mesh = g_objectTypes[m_type].m_mesh;
            break;
        case 2:
            Log("Anim.\n");
            mesh = g_meshItems[g_meshLists[g_objectTypes[m_type].m_list].m_items[g_objectTypes[m_type].m_index]].m_mesh;
            break;
        }
        Log("Hmmm\n");
        if (m_originalMesh != mesh)
            FatalError("%s(%d): Mesh used by object has changed!", SOURCE, 693);
        Log("Hmmm 1\n");
        DamageChanges* changes = g_damages[m_originalMesh]->GetChanges(level, region);
        Log("Hmmm 2\n");
        Log("Euh, hallo?\n");
        Log("l_changes->get_change_count() = %d.\n", changes->m_count);
        int i = 0;
        Log("Euh, hallo?\n");
        while (i < changes->m_count)
        {
            Log("Hmmm %d A\n", i);
            DamageChange* change = &changes->m_items[i];
            if (g_meshes[m_originalMesh].m_normalVertexCount)
            {
                Log("Hmmm %d B\n", i);
                D3DVERTEX vertex = g_meshes[m_originalMesh].GetNormalVertex(change->m_vertex);
                vertex.x += change->m_offset.x;
                vertex.y += change->m_offset.y;
                vertex.z += change->m_offset.z;
                g_meshes[m_damagedMesh].SetVertex(change->m_vertex, vertex);
            }
            if (g_meshes[m_originalMesh].m_vertexCount)
            {
                Log("Hmmm %d C\n", i);
                D3DLVERTEX vertex = g_meshes[m_originalMesh].GetVertex(change->m_vertex);
                vertex.x += change->m_offset.x;
                vertex.y += change->m_offset.y;
                vertex.z += change->m_offset.z;
                g_meshes[m_damagedMesh].SetVertex(change->m_vertex, vertex);
            }
            i++;
            Log("Euh, hallo?\n");
        }
        Log("Hmmm %d\n", i);
    }
    else
        Log("%s(%d): Cannot apply damage to uninitialised object.\n", SOURCE, 670);
}

// FUNCTION: SPEL 0x00474520
int Object::GetMesh()
{
    return g_objectTypes[m_type].GetMesh();
}

// A damaged object is drawn with its own copy of the mesh.
// FUNCTION: SPEL 0x00474580
void Object::Draw()
{
    if (m_damagedMesh != -1 && m_originalMesh != -1)
    {
        switch (g_objectTypes[m_type].m_kind)
        {
        case 1:
        {
            int mesh = g_objectTypes[m_type].m_mesh;
            g_objectTypes[m_type].m_mesh = m_damagedMesh;
            if (m_flags & 2)
                UpdateColor();
            DrawType(m_type);
            CountTrianglesInline(m_type);
            g_objectTypes[m_type].m_mesh = mesh;
            break;
        }
        case 2:
            g_objectTypes[m_type].m_mesh = m_damagedMesh;
            if (m_flags & 2)
                UpdateColor();
            DrawType(m_type);
            CountTrianglesInline(m_type);
            g_objectTypes[m_type].m_mesh = -1;
            break;
        }
    }
    else
    {
        g_textureCache.Use(g_objectTypes[m_type].GetTexture());
        if (m_flags & 2)
            UpdateColor();
        DrawType(m_type);
        CountTrianglesInline(m_type);
    }
    for (int i = 0; i < m_subObjectCount; i++)
    {
        int type = m_subObjects[i];
        D3DMATRIX& matrix = g_objectTypes[type].m_matrix;
        matrix = MultiplyMatrices(g_objectTypes[m_type].m_matrix, matrix);
        DrawType(type);
        CountTriangles(type);
    }
}

// The name is ours. With the operators of vector.h instead, the code is not that of the original.
inline Vector3 Scale(const Vector3& vector, float factor)
{
    Vector3 result;
    result.x = vector.x * factor;
    result.y = vector.y * factor;
    result.z = vector.z * factor;
    return result;
}

// Moves an object for a step in time: its place in the direction it looks, then its angle and its speeds. In a slide
// the velocity of the slide moves it instead of its own.
// FUNCTION: SPEL 0x004749e0
void Object::Integrate(float time, float part, int isHit, int slides, Vector3* slideVelocity)
{
    int angle;
    int back;
    int rounded;
    Vector3 step;
    if (time < 0.0f)
        FatalError("%s[%d] : Illegal dt [%f] while integrating\n", SOURCE, 953, time);
    FloatToInt(angle, g_objectTypes[m_type].m_angle);
    if (slides)
        step = Scale(Scale(*slideVelocity, 10.0f), time);
    else
        step = Scale(Scale(Scale(GetVelocity(), part), 10.0f), time);
    Vector3 move;
    move.x = (Cosine(angle) * step.x) - Sine(angle) * step.z;
    move.z = Cosine(angle) * step.z + Sine(angle) * step.x;
    FloatToInt(rounded, move.x * 10000.0f);
    move.x = (float)rounded;
    move.x *= SPEED_STEP;
    FloatToInt(rounded, move.z * 10000.0f);
    move.z = rounded * SPEED_STEP;
    part = m_turnSpeed * time;
    move.y = 0.0f;
    g_objectTypes[m_type].m_position += move;
    float turn = part * g_sineScale / TWO_PI;
    if (isHit == 0)
        g_objectTypes[m_type].m_angle += turn;
    FloatToInt(back, -turn);
    step.x = Cosine(back) * m_sideSpeed - Sine(back) * m_speed;
    step.y = m_upSpeed;
    step.z = Cosine(back) * m_speed + Sine(back) * m_sideSpeed;
    GetVelocity() = step;
    Vector3 gain = *(Vector3*)&m_forceX * m_inverseMass;
    GetVelocity() += gain * time;
    m_turnSpeed += m_torque * m_inverseInertia * time;
}

// Adds a force on the object at a point of it. The height of the point does not matter.
// FUNCTION: SPEL 0x00474cf0
void Object::AddForce(Vector3 force, Vector3 at)
{
    at.z = -at.z;
    m_forceX += force.x;
    m_forceY += force.y;
    m_forceZ += force.z;
    m_torque += at.x * force.z + force.x * at.z;
}

// Calls the function of every object near the chunk.
// FUNCTION: SPEL 0x00474d50
void HandleObjects(int chunk, int range, int unused)
{
    int firstWrapped, lastWrapped;
    int last = g_objectArray.GetLast();
    int wraps = GetChunkRange(chunk, range, &range, &chunk, &firstWrapped, &lastWrapped);
    for (int i = 0; i <= last; i++)
    {
        if (g_objects[i].m_isOn && g_objectArray.IsUsed(i))
        {
            if ((g_objects[i].m_chunk >= range && g_objects[i].m_chunk <= chunk) || g_objects[i].m_isAlwaysHandled)
            {
                if (g_objects[i].m_frameHandler)
                    g_objects[i].m_frameHandler(i);
            }
            if (wraps && !g_objects[i].m_isAlwaysHandled && g_objects[i].m_chunk >= firstWrapped &&
                g_objects[i].m_chunk <= lastWrapped)
            {
                if (g_objects[i].m_frameHandler)
                    g_objects[i].m_frameHandler(i);
            }
        }
    }
}

// FUNCTION: SPEL 0x00474e80
void DrawObjects(int chunk, int range, int unused1, int unused2)
{
    g_triangleCount = 0;
    g_indexCount = 0;
    if (g_road.m_hasOwnTextures == 0)
    {
        Log("drawing object textured\n");
        DrawObjectsTextured(chunk, range, unused1, unused2);
    }
    else
    {
        Log("drawing normal\n");
        DrawObjectsNormal(chunk, range, unused1, unused2);
    }
    g_alphaObjects.Draw();
    Log("Ready drawing\n");
}

// First calls the function that the game set for this, then draws the objects.
// FUNCTION: SPEL 0x00474f00
void DrawObjectsNormal(int chunk, int range, int unused1, int unused2)
{
    int firstWrapped, lastWrapped;
    int last = g_objectArray.GetLast();
    int wraps = CalcStartAndEndChunk(chunk, range, &range, &chunk, &firstWrapped, &lastWrapped);
    int i;
    for (i = 0; i <= last; i++)
    {
        if (g_objects[i].m_isOn && g_objectArray.IsUsed(i))
        {
            if (g_objects[i].m_chunk >= range && g_objects[i].m_chunk <= chunk && g_objects[i].m_isVisible &&
                g_objects[i].m_shadowType != -1)
                CallShadowFunction(i);
            if (wraps && g_objects[i].m_chunk >= firstWrapped && g_objects[i].m_chunk <= lastWrapped &&
                g_objects[i].m_isVisible && g_objects[i].m_shadowType != -1)
                CallShadowFunction(i);
        }
    }
    for (i = 0; i <= last; i++)
    {
        if (g_objects[i].m_isOn && g_objectArray.IsUsed(i))
        {
            if (g_objects[i].m_chunk >= range && g_objects[i].m_chunk <= chunk && g_objects[i].m_isVisible)
                g_objects[i].Draw();
            if (wraps && g_objects[i].m_chunk >= firstWrapped && g_objects[i].m_chunk <= lastWrapped &&
                g_objects[i].m_isVisible)
                g_objects[i].Draw();
        }
    }
}

// First draws the objects that have their pictures in the main texture, so that this has to be set only once.
// FUNCTION: SPEL 0x00475100
void DrawObjectsTextured(int chunk, int range, int unused1, int unused2)
{
    int count = 0;
    int firstWrapped, lastWrapped;
    int last = g_objectArray.GetLast();
    int wraps = CalcStartAndEndChunk(chunk, range, &range, &chunk, &firstWrapped, &lastWrapped);
    int i;
    for (i = 0; i <= last; i++)
    {
        if (g_objects[i].m_isOn && g_objectArray.IsUsed(i))
        {
            if (g_objects[i].m_chunk >= range && g_objects[i].m_chunk <= chunk && g_objects[i].m_isVisible)
                if (g_textures[g_objectTypes[g_objects[i].m_type].GetTexture()].m_isInMainTexture)
                    g_objects[i].Draw();
            if (wraps && g_objects[i].m_chunk >= firstWrapped && g_objects[i].m_chunk <= lastWrapped &&
                g_objects[i].m_isVisible)
                if (g_textures[g_objectTypes[g_objects[i].m_type].GetTexture()].m_isInMainTexture)
                    g_objects[i].Draw();
            count++;
        }
    }
    for (i = 0; i <= last; i++)
    {
        if (g_objects[i].m_isOn && g_objectArray.IsUsed(i))
        {
            if (g_objects[i].m_chunk >= range && g_objects[i].m_chunk <= chunk && g_objects[i].m_isVisible)
            {
                if (g_objects[i].m_shadowType != -1)
                    CallShadowFunction(i);
                if (!g_textures[g_objectTypes[g_objects[i].m_type].GetTexture()].m_isInMainTexture)
                    g_objects[i].Draw();
            }
            if (wraps && g_objects[i].m_chunk >= firstWrapped && g_objects[i].m_chunk <= lastWrapped &&
                g_objects[i].m_isVisible)
            {
                if (g_objects[i].m_shadowType != -1)
                    CallShadowFunction(i);
                if (!g_textures[g_objectTypes[g_objects[i].m_type].GetTexture()].m_isInMainTexture)
                    g_objects[i].Draw();
            }
        }
    }

    // The original counts the objects, but does not use the number. The compiler leaves the count out when nothing
    // needs it, so this loop stands for something that is no longer there. What that was is not known.
    for (int j = 0; j < count; j++)
    {
    }
}

inline void MoveObject(int object, float time, float part, int isHit, int slides, Vector3* slideVelocity)
{
    if (time < 0.0f)
        time = 0.0f;
    if (g_objects[object].m_flags & 4)
        g_objects[object].IntegrateRk4(object, time, part, isHit, slides, slideVelocity);
    else
        g_objects[object].Integrate(time, part, isHit, slides, slideVelocity);
}

// Moves the objects in the chunks near one, in one or more steps, and handles what they hit.
// FUNCTION: SPEL 0x00475540
void StepObjects(int chunk, int range, int player)
{
    int isHit = 0;
    float part;
    Vector3 slideVelocity;
    float elapsed = g_timing.GetElapsed();
    g_stepCount += 1.0f;
    g_stepTime += (g_timing.GetElapsed()); // the parentheses give the order of the original
    int first, last, firstWrapped, lastWrapped;
    int wraps = GetChunkRange(chunk, range, &first, &last, &firstWrapped, &lastWrapped);
    for (int i = 0; i < MOVING_OBJECT_COUNT; i++)
    {
        if (g_movingObjects[i].m_isUsed)
        {
            int object = g_movingObjects[i].m_object;
            if (g_objects[object].m_isOn && g_objectArray.IsUsed(object) && g_objects[object].m_hasBody == 1)
            {
                g_objects[object].m_sideSpeed = (int)(g_objects[object].m_sideSpeed * 10000.0f) * SPEED_STEP;
                g_objects[object].m_speed = (int)(g_objects[object].m_speed * 10000.0f) * SPEED_STEP;
                int at = g_objects[object].m_chunk;
                float time;
                int steps;
                if (object == g_enginePlayer)
                {
                    time = elapsed * 0.125f;
                    steps = 8;
                }
                else if (g_objects[object].m_flags & 4)
                {
                    time = elapsed * 0.5f;
                    steps = 2;
                }
                else
                {
                    time = elapsed;
                    steps = 1;
                }
                if ((at >= first && at <= last) || g_objects[object].m_isAlwaysHandled)
                {
                    RemoveFromWaypoint(object);
                    for (int step = 0; step < steps; step++)
                    {
                        if (g_collisionsOn && !(g_objects[object].m_flags & 8))
                            part = SweepBox(object, &isHit, time);
                        else
                        {
                            isHit = 0;
                            part = 1.0f;
                        }
                        if ((g_objects[object].m_flags & 4 || object == g_enginePlayer) && g_collisionsOn &&
                            SlideAlongRail(object, time, &slideVelocity, part, &isHit))
                            MoveObject(object, time, part, isHit, 1, &slideVelocity);
                        else
                            MoveObject(object, time, part, isHit, 0, &slideVelocity);
                        g_objectTypes[g_objects[object].m_type].UpdateMatrix();
                        HandleCollision();
                        if (IsCollision())
                        {
                            if (g_objects[object].m_collisionHandler && !g_objects[object].m_isHit)
                                g_objects[object].m_collisionHandler(object);
                            g_objects[object].m_isHit = 1;
                            g_objects[g_collision.m_object].m_isHit = 1;
                            if (g_collision.m_isBetweenObjects == 1)
                            {
                                if (g_objects[g_collision.m_other].m_collisionHandler &&
                                    !g_objects[g_collision.m_other].m_isHit)
                                {
                                    g_objects[g_collision.m_other].m_collisionHandler(g_collision.m_other);
                                    g_objects[g_collision.m_other].m_isHit = 1;
                                }
                            }
                        }
                        else
                            g_objects[object].m_isHit = 0;
                    }
                    UpdateChunk(object);
                    if (object == player)
                    {
                        if (g_objects[object].m_flags & 1)
                            AddToWaypoint(object, 1);
                    }
                    else if (g_objects[object].m_flags & 1)
                        AddToWaypoint(object, 0);
                    HandleObject(object);
                }
                // The original has the same code again for the chunks past the start or the finish.
                if (wraps && !g_objects[object].m_isAlwaysHandled && at >= firstWrapped && at <= lastWrapped)
                {
                    RemoveFromWaypoint(object);
                    for (int step = 0; step < steps; step++)
                    {
                        if (g_collisionsOn && !(g_objects[object].m_flags & 8))
                            part = SweepBox(object, &isHit, time);
                        else
                        {
                            isHit = 0;
                            part = 1.0f;
                        }
                        if ((g_objects[object].m_flags & 4 || object == g_enginePlayer) && g_collisionsOn &&
                            SlideAlongRail(object, time, &slideVelocity, part, &isHit))
                            MoveObject(object, time, part, isHit, 1, &slideVelocity);
                        else
                            MoveObject(object, time, part, isHit, 0, &slideVelocity);
                        g_objectTypes[g_objects[object].m_type].UpdateMatrix();
                        HandleCollision();
                        if (IsCollision())
                        {
                            if (g_objects[object].m_collisionHandler && !g_objects[object].m_isHit)
                                g_objects[object].m_collisionHandler(object);
                            g_objects[object].m_isHit = 1;
                            g_objects[g_collision.m_object].m_isHit = 1;
                            if (g_collision.m_isBetweenObjects == 1)
                            {
                                if (g_objects[g_collision.m_other].m_collisionHandler &&
                                    !g_objects[g_collision.m_other].m_isHit)
                                {
                                    g_objects[g_collision.m_other].m_collisionHandler(g_collision.m_other);
                                    g_objects[g_collision.m_other].m_isHit = 1;
                                }
                            }
                        }
                        else
                            g_objects[object].m_isHit = 0;
                    }
                    UpdateChunk(object);
                    if (object == player)
                    {
                        if (g_objects[object].m_flags & 1)
                            AddToWaypoint(object, 1);
                    }
                    else if (g_objects[object].m_flags & 1)
                        AddToWaypoint(object, 0);
                    HandleObject(object);
                }
                g_objects[object].ClearForces();
            }
        }
    }
}

// How an object moves on in the same step after it hit something: with its velocity pushed off the thing, up to
// the next hit. The velocity of the object itself stays the same. 0 when it hit nothing, could not move at all or
// moves away already.
// FUNCTION: SPEL 0x00475c80
int SlideAlongRail(int object, float time, Vector3* slideVelocity, float hitPart, int* hit)
{
    if (hitPart == 0.0f || !IsCollision())
        return 0;
    Collision keep = g_collision;
    Vector3 velocity = g_objects[object].GetVelocity();
    Vector3 normal = g_collision.m_normal;
    float s = DotProduct(velocity, normal);
    if (s > 0.0f)
        return 0;
    s -= 10.0f;
    if (g_objects[object].m_flags & 0x10)
    {
        float push = -(normal.z * s);
        g_objects[object].m_speed += push;
    }
    else
        g_objects[object].GetVelocity() += normal * -s;
    int isHit;
    float part = SweepBox(object, &isHit, time);
    if (isHit == 1)
        *hit = 1;
    *slideVelocity = g_objects[object].GetVelocity() * part;
    g_objects[object].GetVelocity() = velocity;
    g_collision = keep;
    return 1;
}

// An object can have ten others as parts of it.
// FUNCTION: SPEL 0x00475e40
void AddSubObject(int object, int list, int item, Vector3 position, Vector3 angle)
{
    int count = g_objects[object].m_subObjectCount;
    if (count >= SUB_OBJECT_COUNT)
        FatalError("%s[%d] : No more sub-objects available\n", SOURCE, 1751);
    int type = CreateObjectType(position, angle, list, item, DoNothing);
    g_objects[object].SetSubObject(count, type);
    g_objectTypes[type].m_matrixMode = 2;
    g_objectTypes[type].m_object = object;
    g_objects[object].m_subObjectCount++;
    g_objectTypes[type].UpdateMatrix();
}

// The original does not turn the new one right away, as the function above does.
// FUNCTION: SPEL 0x00475f50
void AddSubObjectMesh(int object, int mesh, int texture, Vector3 position, Vector3 angle)
{
    int count = g_objects[object].m_subObjectCount;
    if (count >= SUB_OBJECT_COUNT)
        FatalError("%s[%d] : No more sub-objects available\n", SOURCE, 1775);
    int type = CreateMeshType(position, angle, mesh, texture, DoNothing);
    g_objects[object].SetSubObject(count, type);
    g_objectTypes[type].m_matrixMode = 2;
    g_objectTypes[type].m_object = object;
    g_objects[object].m_subObjectCount++;
}

// FUNCTION: SPEL 0x00476050
void FreeSubObjects(int object)
{
    int count = g_objects[object].m_subObjectCount;
    if (count >= SUB_OBJECT_COUNT)
        FatalError("%s[%d] : Illegal amount of subobjects(%d) to free\n", SOURCE, 1797, count);
    for (int i = 0; i < count; i++)
    {
        int type = g_objects[object].FindSubObject(i);
        g_objectTypes[type].m_isVisible = 0;
        DeleteObjectType(type);
    }
    g_objects[object].m_subObjectCount = 0;
}

// Works out the change of a state in a step and adds it to that state. The position changes in the direction of the
// object.
// FUNCTION: SPEL 0x00476120
void MotionState::Step(const MotionState* from, MotionChange* change, float time)
{
    int angle;
    change->m_velocity = (from->m_force * from->m_inverseMass) * time;
    change->m_position = Vector3(time * from->m_velocity.x, time * from->m_velocity.y, time * from->m_velocity.z);
    change->m_turnSpeed = time * (from->m_torque * from->m_inverseInertia);
    change->m_angle = (from->m_turnSpeed) * time;
    m_velocity = from->m_velocity + change->m_velocity;
    m_turnSpeed = from->m_turnSpeed + change->m_turnSpeed;
    FloatToInt(angle, m_angle);
    Vector3 move;
    move.x = Cosine(angle) * change->m_position.x - Sine(angle) * change->m_position.z;
    move.z = (Cosine(angle) * change->m_position.z) + Sine(angle) * change->m_position.x;
    Vector3 scaled = move * 10.0f;
    scaled.y = 0.0f;
    m_position = scaled + from->m_position;
    m_angle = change->m_angle * g_sineScale / TWO_PI + from->m_angle;
    m_inverseMass = from->m_inverseMass;
    m_inverseInertia = from->m_inverseInertia;
}

// Moves an object like Integrate, but for objects whose force depends on where they are. It asks for the force four
// times and takes the weighted average of the four changes, which is the method of Runge and Kutta. In a slide the
// turned speed moves the object, with the speed to the side written into the velocity of the slide.
// The reference, heading and sixth are needed: with fewer names in the function the compiler loads the angle and
// the mask of the sines in the other order. The parentheses give the order of the original as well.
// FUNCTION: SPEL 0x004762b0
void Object::IntegrateRk4(int object, float time, float part, int isHit, int slides, Vector3* slideVelocity)
{
    int angle;
    int turn;
    MotionState state;
    MotionState start;
    MotionChange first;
    MotionChange second;
    MotionChange third;
    MotionChange fourth;
    Vector3 move;
    if (!g_objects[object].m_getForce)
        FatalError("%s):%d Object has not RK4 callback function installed", SOURCE, 1888);
    float half = time * 0.5f;
    const float sixth = 1.0f / 6.0f;
    state.m_angle = g_objectTypes[m_type].m_angle;
    Vector3& velocity = GetVelocity();
    state.m_velocity = velocity;
    state.m_position = g_objectTypes[m_type].m_position;
    float heading = g_objectTypes[m_type].m_angle;
    FloatToInt(angle, heading);
    if (slides)
    {
        slideVelocity->x = (m_sideSpeed);
        move.x = Cosine(angle) * slideVelocity->x - Sine(angle) * slideVelocity->z;
        move.z = (Sine(angle) * slideVelocity->x) + Cosine(angle) * slideVelocity->z;
        move.y = 0.0f;
        move *= 10.0f;
        g_objectTypes[m_type].m_position += move * time;
    }
    else
    {
        move.x = Cosine(angle) * m_sideSpeed - Sine(angle) * m_speed;
        move.z = (Sine(angle) * m_sideSpeed) + Cosine(angle) * m_speed;
        move.y = 0.0f;
        move *= 10.0f;
        g_objectTypes[m_type].m_position += move * part * time;
    }
    FloatToInt(turn, (time * m_turnSpeed) * g_sineScale / TWO_PI);
    if (isHit != 1)
        g_objectTypes[m_type].m_angle += turn;
    g_objects[object].m_getForce(&state, object);
    start.m_force = state.m_force;
    start.m_torque = m_torque;
    start.m_turnSpeed = m_turnSpeed;
    start.m_angle = g_objectTypes[m_type].m_angle;
    start.m_inverseInertia = m_inverseInertia;
    start.m_velocity = velocity;
    start.m_position = g_objectTypes[m_type].m_position;
    start.m_inverseMass = m_inverseMass;
    state.Step(&start, &first, half);
    g_objects[object].m_getForce(&state, object);
    start.m_force = state.m_force;
    state.Step(&start, &second, half);
    g_objects[object].m_getForce(&state, object);
    start.m_force = state.m_force;
    state.Step(&start, &third, time);
    g_objects[object].m_getForce(&state, object);
    start.m_force = state.m_force;
    state.Step(&start, &fourth, time);
    move.x = Cosine(-turn) * m_sideSpeed - Sine(-turn) * m_speed;
    move.y = m_upSpeed;
    move.z = Sine(-turn) * m_sideSpeed + Cosine(-turn) * m_speed;
    velocity = move;
    velocity += (first.m_velocity + 2.0f * (second.m_velocity + third.m_velocity) + fourth.m_velocity) * sixth;
    float change = (first.m_turnSpeed + (second.m_turnSpeed + third.m_turnSpeed) * 2.0f + fourth.m_turnSpeed) * sixth;
    GetTurnSpeed() += Vector3(change, change, change);
    g_objects[object].ClearForces();
}

// TEMPLATE: SPEL 0x00476820
// T_ARRAY<Object>::Allocate

#pragma auto_inline(on)

// SYNTHETIC: SPEL 0x00476980
// $CRT_CPP_Initializer
