// The table of the things that are drawn. Original file: C:\libraries\dx3d\Object3d.cpp. The names
// are ours.
//
// FatalError gets the path and the line of the original source, so they are written out here.
#define ARRAY_CHECKS

#include "d3dev.h"
#include "d3dutils.h"
#include "draworder.h"
#include "math3d.h"
#include "mesh_list.h"
#include "object3d.h"

#define SOURCE "C:\\libraries\\dx3d\\Object3d.cpp"

int NewObjectType();

// GLOBAL: SPEL 0x005087ac
int g_rotationOrder = 1;

// GLOBAL: SPEL 0x0058abf0
// g_objectTypeArray
T_ARRAY<ObjectType> g_objectTypeArray("_d3d_objects", "c_3dobject");

// GLOBAL: SPEL 0x0058ac40
// g_meshItemArray
T_ARRAY<MeshItem> g_meshItemArray("frame3d_ptr", "frame3d_t");

// GLOBAL: SPEL 0x0058ac88
// g_meshListArray
T_ARRAY<MeshList> g_meshListArray("anims3d_ptr", "anim3d_t");

// Nothing reads it.
// GLOBAL: SPEL 0x0058ac3c
int g_drawnObjectCount;

// FUNCTION: SPEL 0x004819d0
void SetRotationOrder(int order)
{
    g_rotationOrder = order;
}

// FUNCTION: SPEL 0x004819e0
int AllocateObjectTypes(int count)
{
    g_objectTypeArray.Allocate(count);
    AllocateDrawOrder(1000);
    return 0;
}

// FUNCTION: SPEL 0x00481a00
void DeleteObjectType(int type)
{
    g_objectTypeArray[type].m_unk0x91 = -1;
    g_objectTypeArray[type].m_matrixMode = 1;
    g_objectTypeArray.GetData(type, SOURCE, 66).m_mesh = -1;
    g_objectTypeArray.GetData(type, SOURCE, 67).m_texture = -1;
    g_objectTypeArray.Free(type);
}

// FUNCTION: SPEL 0x00481cd0
void DeleteObjectTypes()
{
    g_objectTypeArray.Delete();
    DeleteDrawOrder();
}

// FUNCTION: SPEL 0x00481d60
int CreateMeshType(int mesh, int texture, int (*handler)())
{
    int type = NewObjectType();
    g_objectTypeArray.GetData(type, SOURCE, 84).m_kind = 1;
    g_objectTypeArray.GetData(type, SOURCE, 86).m_mesh = mesh;
    g_objectTypeArray.GetData(type, SOURCE, 87).m_texture = texture;
    g_objectTypeArray.GetData(type, SOURCE, 89).m_handler = handler;
    g_objectTypeArray.GetData(type, SOURCE, 90).m_unk0x91 = 1;
    return type;
}

// FUNCTION: SPEL 0x00482050
int NewObjectType()
{
    return g_objectTypeArray.New();
}

// FUNCTION: SPEL 0x004820f0
int CreateMeshType(Vector3 position, Vector3 angle, int mesh, int texture, int (*handler)())
{
    int type = NewObjectType();
    g_objectTypeArray.GetData(type, SOURCE, 115).m_kind = 1;
    g_objectTypeArray.GetData(type, SOURCE, 117).m_mesh = mesh;
    g_objectTypeArray.GetData(type, SOURCE, 118).m_texture = texture;
    g_objectTypeArray.GetData(type, SOURCE, 119).m_position = position;
    g_objectTypeArray.GetData(type, SOURCE, 120).GetAngles() = angle;
    g_objectTypeArray.GetData(type, SOURCE, 122).m_handler = handler;
    g_objectTypeArray.GetData(type, SOURCE, 123).m_unk0x91 = 1;
    return type;
}

// FUNCTION: SPEL 0x00482420
int CreateObjectType(int list, int index, int (*handler)())
{
    int type = NewObjectType();
    g_objectTypeArray.GetData(type, SOURCE, 132).m_kind = 2;
    g_objectTypeArray.GetData(type, SOURCE, 133).m_list = list;
    g_objectTypeArray.GetData(type, SOURCE, 134).m_index = index;
    g_objectTypeArray.GetData(type, SOURCE, 136).m_handler = handler;
    g_objectTypeArray.GetData(type, SOURCE, 137).m_unk0x91 = 1;
    return type;
}

// FUNCTION: SPEL 0x00482740
int CreateObjectType(Vector3 position, Vector3 angle, int list, int index, int (*handler)())
{
    int type = NewObjectType();
    g_objectTypeArray.GetData(type, SOURCE, 162).m_kind = 2;
    g_objectTypeArray.GetData(type, SOURCE, 163).m_list = list;
    g_objectTypeArray.GetData(type, SOURCE, 164).m_index = index;
    g_objectTypeArray.GetData(type, SOURCE, 166).m_position = position;
    g_objectTypeArray.GetData(type, SOURCE, 167).GetAngles() = angle;
    g_objectTypeArray.GetData(type, SOURCE, 169).m_handler = handler;
    g_objectTypeArray.GetData(type, SOURCE, 170).m_unk0x91 = 1;
    return type;
}

// The handler of an object that does nothing by itself.
// FUNCTION: SPEL 0x00482aa0
int DoNothing()
{
    return 0;
}

// FUNCTION: SPEL 0x00482ab0
ObjectType::ObjectType()
{
    m_unk0x8c = -1;
    m_texture = -1;
    m_mesh = -1;
    m_unk0x91 = -1;
    m_index = -1;
    m_list = -1;
    m_kind = 2;
    m_matrixMode = 1;
    m_position = Vector3(0.0f, 0.0f, 0.0f);
    GetAngles() = Vector3(0.0f, 0.0f, 0.0f);
    m_velocity = Vector3(0.0f, 0.0f, 0.0f);
    m_scale = Vector3(1.0f, 1.0f, 1.0f);
    m_matrix = g_identityMatrix;
    m_handler = DoNothing;
    m_isVisible = 1;
    m_shadeMode = 0;
}

// FUNCTION: SPEL 0x00482be0
void ObjectType::Update()
{
    if (m_matrixMode == 1)
        UpdateMatrix();
}

// FUNCTION: SPEL 0x00482bf0
void ObjectType::UpdateMatrix()
{
    m_matrix = g_identityMatrix;
    switch (g_rotationOrder)
    {
    default:
        if (m_pitch != 0.0f)
            m_matrix = MultiplyMatrices(RotateX((int)m_pitch), m_matrix);
        if (m_angle != 0.0f)
            m_matrix = MultiplyMatrices(RotateY((int)m_angle), m_matrix);
        if (m_roll != 0.0f)
            m_matrix = MultiplyMatrices(RotateZ((int)m_roll), m_matrix);
        break;
    case 2:
        if (m_pitch != 0.0f)
            m_matrix = MultiplyMatrices(RotateX((int)m_pitch), m_matrix);
        if (m_angle != 0.0f)
            m_matrix = MultiplyMatrices(RotateY((int)m_angle), m_matrix);
        if (m_roll != 0.0f)
            m_matrix = MultiplyMatrices(RotateZ((int)m_roll), m_matrix);
        break;
    case 1:
        if (m_roll != 0.0f)
            m_matrix = MultiplyMatrices(RotateZ((int)m_roll), m_matrix);
        if (m_angle != 0.0f)
            m_matrix = MultiplyMatrices(RotateY((int)m_angle), m_matrix);
        if (m_pitch != 0.0f)
            m_matrix = MultiplyMatrices(RotateX((int)m_pitch), m_matrix);
        break;
    case 0:
        if (m_roll != 0.0f)
            m_matrix = MultiplyMatrices(RotateZ((int)m_roll), m_matrix);
        if (m_pitch != 0.0f)
            m_matrix = MultiplyMatrices(RotateX((int)m_pitch), m_matrix);
        if (m_angle != 0.0f)
            m_matrix = MultiplyMatrices(RotateY((int)m_angle), m_matrix);
        break;
    }
    m_matrix(3, 0) = m_position.x;
    m_matrix(3, 1) = m_position.y;
    m_matrix(3, 2) = m_position.z;
    ScaleMatrix(m_matrix, m_scale);
}

// FUNCTION: SPEL 0x00482f90
void ObjectType::Draw()
{
    Update();
    int texture;
    if (m_texture == -1)
        texture = g_meshItemArray.GetData(g_meshListArray.GetData(m_list, SOURCE, 400).m_items[m_index], SOURCE, 400)
                      .m_texture;
    else
        texture = m_texture;
    int mesh;
    if (m_mesh == -1)
        mesh = g_meshItemArray.GetData(g_meshListArray.GetData(m_list, SOURCE, 407).m_items[m_index], SOURCE, 407)
                   .m_mesh;
    else
        mesh = m_mesh;
    g_d3dDevice.SetWorld(m_matrix);
    g_drawnObjectCount++;
    if (m_shadeMode)
        g_d3dDevice.EnableAlphaBlend();
    else
        g_d3dDevice.DisableAlphaBlend();
    DrawMesh(mesh, texture);
}

// TEMPLATE: SPEL 0x00483310
// T_ARRAY<ObjectType>::Allocate

// TEMPLATE: SPEL 0x00483470
// T_ARRAY<ObjectType>::GetData
