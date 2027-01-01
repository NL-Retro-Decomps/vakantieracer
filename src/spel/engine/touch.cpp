// Whether two objects are close to each other. The code lies between Rd_main.cpp and rd_triangle.cpp, and its two
// start-up functions (0x0047cc20 and 0x0047ce40) show that it is a file of its own. The program has no name for
// it. The names are ours.
#include <string> // the original has its start-up function here (0x0047ce40)

#include "collision.h"
#include "mesh.h"
#include "object.h"

// GLOBAL: SPEL 0x00565b68
BoxHit g_boxHit;

inline float GetMeshRadius(int mesh)
{
    return g_meshes[mesh].m_bounds.m_radius;
}

// FUNCTION: SPEL 0x0047cc30
int DoObjectsTouch(int object, int other)
{
    int mesh = g_objects[object].GetMesh();
    int otherMesh = g_objects[other].GetMesh();
    Vector3 offset =
        g_objectTypes[g_objects[object].m_type].m_position - g_objectTypes[g_objects[other].m_type].m_position;
    float range = GetMeshRadius(mesh) + GetMeshRadius(otherMesh);
    if (offset.x * offset.x + offset.z * offset.z < range * range)
        return 1;
    return 0;
}

// The same with wider circles, and the other object moved on by half its velocity. The
// brackets in the last test are needed for the same code.
// FUNCTION: SPEL 0x0047cd00
int AreObjectsNear(int object, int other)
{
    int mesh = g_objects[object].GetMesh();
    int otherMesh = g_objects[other].GetMesh();
    Vector3 position = g_objectTypes[g_objects[object].m_type].m_position;
    Vector3 otherPosition =
        g_objectTypes[g_objects[other].m_type].m_position + g_objects[other].GetVelocity() * 0.5f;
    Vector3 offset = position - otherPosition;
    float range = GetMeshRadius(mesh) * 1.25f;
    range += GetMeshRadius(otherMesh) * 1.25f;
    range += (g_objects[other].m_sideSpeed + g_objects[other].m_upSpeed) * 0.5f;
    if ((offset.x * offset.x) + (offset.z * offset.z) < range * range)
        return 1;
    return 0;
}

// SYNTHETIC: SPEL 0x0047ce40
// $CRT_CPP_Initializer
