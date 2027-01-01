// The boxes that objects collide with, and the last collision. Defined in bbox.cpp and obj_phys.cpp;
// the names are ours.
#ifndef COLLISION_H
#define COLLISION_H

#include "vector.h"

// The corners go round, from the lowest x and z over the highest x. They are relative to the
// position and not turned yet.
struct Box
{
    Vector3 m_corners[4];
    Vector3 m_position;
    float m_radius;
    int m_object;
    int m_angle;
    int m_isObject; // 0 for a piece of the rail
};

// A corner of one box that comes into another one.
struct BoxHit
{
    int m_isHit;
    Vector3 m_place;
    char m_unk0x10[0x20 - 0x10];
    int m_edge;
};

struct Collision
{
    int m_isHit;
    int m_isBetweenObjects; // 0 when one of the two is the rail
    int m_object;
    int m_other;
    Vector3 m_place;
    Vector3 m_normal;
};

extern Collision g_collision; // 0x00565b30

bool IsObjectClear(int object);
void GetEdgeNormal(Vector3* normal, int edge, Box* box, int angle);

// How far the object gets in this time before it hits something, from 0 to 1.
float SweepBox(int object, int* isHit, float time); // 0x0047d4a0

void RecordCollision(Box* box, Box* other, BoxHit* hit);
void DoNothing(Box* box, Box* other, BoxHit* hit);
void ClearCollision();
void HandleCollision();
int IsCollision();

#endif
