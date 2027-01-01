// The table of the things that are drawn. Defined in object3d.cpp; the names are ours. The messages
// of the program call the array _d3d_objects and its type c_3dobject.
#ifndef OBJECT3D_H
#define OBJECT3D_H

#include "../t_array.h"
#include "vector.h"

// What an object looks like and how it stands in the world. The members lie at odd addresses, so
// it is packed.
#pragma pack(push, 1)
struct ObjectType
{
    ObjectType();
    ~ObjectType() {}

    int GetMesh();
    int FindMesh();
    int GetTexture();
    void Update();
    void UpdateMatrix();
    void Draw();

    Vector3& GetAngles() { return *(Vector3*)&m_pitch; }
    void Turn(const Vector3& turn) { GetAngles() += turn; }

    int m_kind; // 1 one mesh, 2 a mesh from a list
    int m_list;
    int m_index;
    int m_object;
    D3DMATRIX m_matrix;
    Vector3 m_position;
    Vector3 m_velocity; // only used for wheels; the name is likely
    char m_unk0x68[0x74 - 0x68];
    float m_pitch;
    float m_angle; // 4096 is a full turn
    float m_roll;
    Vector3 m_scale;
    int m_unk0x8c;
    char m_isVisible;
    int m_isInUse; // 1 from when it is made until it is deleted, else -1
    int m_texture;
    int m_mesh;
    int (*m_handler)();
    int m_matrixMode;
    int m_shadeMode; // how it is drawn over what is behind it
};
#pragma pack(pop)

extern T_ARRAY<ObjectType> g_objectTypeArray; // 0x0058abf0

// An operator of the array instead of this does not give the code of the original.
#define g_objectTypes g_objectTypeArray.m_items

void SetRotationOrder(int order);
int AllocateObjectTypes(int count);
void DeleteObjectType(int type);
void DeleteObjectTypes();
int CreateMeshType(int mesh, int texture, int (*handler)());
int CreateMeshType(Vector3 position, Vector3 angle, int mesh, int texture, int (*handler)());
int CreateObjectType(int list, int index, int (*handler)());
int CreateObjectType(Vector3 position, Vector3 angle, int list, int index, int (*handler)());
int DoNothing();

#endif
