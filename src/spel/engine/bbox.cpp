// The boxes that objects collide with. Original file: RED\Engine\prog\Bbox.cpp. The names are ours.
//
// FatalError gets the path and the line of the original source, so they are written out here.
#include <float.h>

#include "../dxdraw/initlib.h"
#include "collision.h"
#include "float_to_int.h"
#include "ifc_main.h"
#include "math3d.h"
#include "mesh.h"
#include "object.h"
#include "rail.h"
#include "waypoint.h"

#define SOURCE "D:\\Work\\RED\\Engine\\prog\\Bbox.cpp"

const int BOX_COUNT = 200;

float ClipCorners(Vector3* inside, Vector3* corners, Vector3 step, int* corner, int* edge);
void GetTurnedCorners(Vector3* corners, Box* box);
void TurnCorners(Vector3* corners, int angle);
void TurnVector(Vector3* result, Vector3* vector, int angle);
bool HasCornerInside(Box* box, Box* other);
bool HasEdgeInside(Box* box, Box* other);
float SweepBox(Box* box, Box* other, Vector3* step);
int HitBox(Box* box, Box* other);

extern BoxHit g_boxHit; // 0x00565b68

// GLOBAL: SPEL 0x00565b90
Box g_boxes[BOX_COUNT];

// GLOBAL: SPEL 0x005696f0
int g_boxCount;

// GLOBAL: SPEL 0x005696f4
int g_unk0x005696f4; // only set to 0

// How far something turns in this time, in steps of the table of sines. The result goes through speed: SweepBox
// does not match when it is returned at once.
inline float GetTurn(float speed, float time)
{
    speed = speed * g_sineScale * time / TWO_PI;
    return speed;
}

inline float GetAngle(int object)
{
    return g_objectTypes[g_objects[object].m_type].m_angle;
}

inline Box& GetNextBox()
{
    return g_boxes[g_boxCount];
}

// FUNCTION: SPEL 0x0047cf30
void AddObjectBox(int object)
{
    int mesh = g_objects[object].GetMesh();
    if (g_objects[object].m_unk0x58)
    {
        if (g_boxCount >= BOX_COUNT)
            FatalError("%s[%d] : Max nb of bboxs reached!\n", SOURCE, 82);
        g_boxes[g_boxCount].m_corners[0] = g_meshes[mesh].m_bounds.m_corners[0];
        g_boxes[g_boxCount].m_corners[1] = g_meshes[mesh].m_bounds.m_corners[1];
        g_boxes[g_boxCount].m_corners[2] = g_meshes[mesh].m_bounds.m_corners[5];
        g_boxes[g_boxCount].m_corners[3] = g_meshes[mesh].m_bounds.m_corners[4];
        g_boxes[g_boxCount].m_position = g_objectTypes[g_objects[object].m_type].m_position;
        FloatToInt(g_boxes[g_boxCount].m_angle, GetAngle(object));
        float radius = (g_meshes[mesh].m_bounds.m_radius);
        GetNextBox().m_radius = 4.0f + radius;
        GetNextBox().m_object = object;
        GetNextBox().m_isObject = 1;
        g_boxCount++;
    }
}

// FUNCTION: SPEL 0x0047d0d0
void AddRailBox(int chunk, int index)
{
    int rail = g_chunks[chunk].m_rails[index];
    float length = (g_rails[rail].m_length);
    if (g_boxCount >= BOX_COUNT)
        FatalError("%s[%d] : Max nb of bboxs reached!\n", SOURCE, 119);
    g_boxes[g_boxCount].m_corners[0] = Vector3(-10.0f, 0.0f, -1.0f);
    g_boxes[g_boxCount].m_corners[1] = Vector3(0.0f, 0.0f, -1.0f);
    g_boxes[g_boxCount].m_corners[2] = Vector3(0.0f, 0.0f, length + 1.0f);
    g_boxes[g_boxCount].m_corners[3] = Vector3(-10.0f, 0.0f, length + 1.0f);
    g_boxes[g_boxCount].m_position = g_rails[rail].m_position;
    FloatToInt(g_boxes[g_boxCount].m_angle, (g_rails[rail].m_angle));
    g_boxes[g_boxCount].m_radius = 0;
    g_boxes[g_boxCount].m_object = -1;
    g_boxes[g_boxCount].m_isObject = 0;
    g_boxCount++;
}

// FUNCTION: SPEL 0x0047d260
void GetObjectBox(int object, Box* box)
{
    int mesh = g_objects[object].GetMesh();
    box->m_corners[0] = g_meshes[mesh].m_bounds.m_corners[0];
    box->m_corners[1] = g_meshes[mesh].m_bounds.m_corners[1];
    box->m_corners[2] = g_meshes[mesh].m_bounds.m_corners[5];
    box->m_corners[3] = g_meshes[mesh].m_bounds.m_corners[4];
    box->m_position = g_objectTypes[g_objects[object].m_type].m_position;
    FloatToInt(box->m_angle, GetAngle(object));
    float radius = (g_meshes[mesh].m_bounds.m_radius);
    box->m_radius = radius;
    box->m_object = object;
    box->m_isObject = 1;
}

// Adds the boxes of the rails and the objects that are not far from an object.
// FUNCTION: SPEL 0x0047d390
void AddBoxesNear(int object)
{
    int chunk = g_objects[object].m_chunk;
    int i;
    if (!g_objects[object].m_unk0x5c)
    {
        for (i = -1; i < 2; i++)
        {
            int place = WrapChunk(chunk + i);
            int count = g_chunks[place].m_railCount;
            for (int j = 0; j < count; j++)
                AddRailBox(place, j);
        }
    }
    for (i = 0; i < MOVING_OBJECT_COUNT; i++)
    {
        if (g_movingObjects[i].m_isUsed && g_movingObjects[i].m_object != object &&
            ChunkDistance(g_objects[object].m_chunk, g_objects[g_movingObjects[i].m_object].m_chunk) < 10 &&
            g_movingObjects[i].m_object != g_objects[object].m_unk0x40 &&
            g_movingObjects[i].m_object != g_objects[object].m_unk0x44 &&
            !(g_objects[g_movingObjects[i].m_object].m_unk0x18 & 8))
            AddObjectBox(g_movingObjects[i].m_object);
    }
}

// It looks ten times as far ahead as the object moves. When the object also turns, it only counts as a hit
// if a corner of a box lies inside another one after the turn.
// FUNCTION: SPEL 0x0047d4a0
float SweepBox(int object, int* isHit, float time)
{
    Box own;
    Vector3 turned;
    float part = 1.0f;
    int hit = 0;
    int i;
    ClearCollision();
    g_boxHit.m_isHit = 0;
    if (g_objects[object].m_sideSpeed == 0.0f && g_objects[object].m_speed == 0.0f &&
        g_objects[object].m_turnSpeed == 0.0f)
    {
        *isHit = 1;
        return 0.0f;
    }
    if (!g_objects[object].m_unk0x58)
    {
        *isHit = 0;
        return 1.0f;
    }

    g_boxCount = 0;
    AddBoxesNear(object);
    GetObjectBox(object, &own);
    for (i = 0; i < g_boxCount; i++)
    {
        Box& box = g_boxes[i];
        Vector3 velocity;
        TurnVector(&velocity, &g_objects[object].GetVelocity(), own.m_angle - box.m_angle);
        Vector3 step = velocity * time * 10.0f;
        g_unk0x005696f4 = 0;
        g_boxHit.m_isHit = 0;
        float clip = SweepBox(&box, &own, &step);
        if (clip < part)
        {
            if (!(g_objects[object].m_unk0x18 & 4) || box.m_object != -1)
                part = clip;
            RecordCollision(&box, &own, &g_boxHit);
        }
        g_boxHit.m_isHit = 0;
        Vector3 back = -(g_objects[object].GetVelocity() * time * 10.0f);
        clip = SweepBox(&own, &box, &back);
        if (clip < part)
        {
            if (!(g_objects[object].m_unk0x18 & 4) || box.m_object != -1)
                part = clip;
            RecordCollision(&own, &box, &g_boxHit);
        }
    }

    TurnVector(&turned, &g_objects[object].GetVelocity(), own.m_angle);
    own.m_position += turned * (part * time * 10.0f);
    own.m_angle += (int)(g_objects[object].m_turnSpeed > 0.0f ? ceil(GetTurn(g_objects[object].m_turnSpeed, time))
                                                              : floor(GetTurn(g_objects[object].m_turnSpeed, time)));
    if (g_objects[object].m_turnSpeed != 0.0f)
    {
        for (i = 0; i < g_boxCount; i++)
        {
            Box& box = g_boxes[i];
            g_boxHit.m_isHit = 0;
            if (HitBox(&box, &own))
            {
                if (!IsCollision())
                    DoNothing(&box, &own, &g_boxHit);
                hit = 1;
            }
            g_boxHit.m_isHit = 0;
            if (HitBox(&own, &box))
            {
                if (!IsCollision())
                    DoNothing(&own, &box, &g_boxHit);
                hit = 1;
            }
        }
    }
    else
    {
        hit = 0;
    }
    *isHit = g_objects[object].m_unk0x18 & 4 ? 0 : hit;
    return part;
}

// How far the corners of a box can move before one of them comes into the other box, from 0 to 1. The first part is
// the same in the next functions; as an inline function it does not give the code of the original.
// FUNCTION: SPEL 0x0047d990
float SweepBox(Box* box, Box* other, Vector3* step)
{
    Vector3 inside[4];
    Vector3 corners[4];
    corners[0] = box->m_corners[0];
    corners[1] = box->m_corners[1];
    corners[2] = box->m_corners[2];
    corners[3] = box->m_corners[3];
    GetTurnedCorners(inside, other);
    Vector3 offset = other->m_position - box->m_position;
    inside[0].x += offset.x;
    inside[1].x += offset.x;
    inside[2].x += offset.x;
    inside[3].x += offset.x;
    inside[0].y += offset.y;
    inside[1].y += offset.y;
    inside[2].y += offset.y;
    inside[3].y += offset.y;
    inside[0].z += offset.z;
    inside[1].z += offset.z;
    inside[2].z += offset.z;
    inside[3].z += offset.z;
    TurnCorners(inside, -box->m_angle);

    int corner;
    int edge;
    float part = ClipCorners(inside, corners, *step, &corner, &edge);
    if (corner != -1)
    {
        g_boxHit.m_isHit = 1;
        g_boxHit.m_place = other->m_corners[corner];
        g_boxHit.m_edge = edge;
    }
    if (part > 1.0f || part < 0.0f)
        FatalError("%s[%d] : Clip cannot be [%f]\n", SOURCE, 472, part);
    return part;
}

// Whether a corner of the other box lies in this one. It is recorded as a hit.
// FUNCTION: SPEL 0x0047db80
int HitBox(Box* box, Box* other)
{
    Vector3 inside[4];
    Vector3 corners[4];
    corners[0] = box->m_corners[0];
    corners[1] = box->m_corners[1];
    corners[2] = box->m_corners[2];
    corners[3] = box->m_corners[3];
    GetTurnedCorners(inside, other);
    Vector3 offset = other->m_position - box->m_position;
    inside[0].x += offset.x;
    inside[1].x += offset.x;
    inside[2].x += offset.x;
    inside[3].x += offset.x;
    inside[0].y += offset.y;
    inside[1].y += offset.y;
    inside[2].y += offset.y;
    inside[3].y += offset.y;
    inside[0].z += offset.z;
    inside[1].z += offset.z;
    inside[2].z += offset.z;
    inside[3].z += offset.z;
    TurnCorners(inside, -box->m_angle);

    for (int i = 0; i < 4; i++)
    {
        if (inside[i].x > corners[0].x && inside[i].x < corners[1].x && inside[i].z > corners[0].z &&
            inside[i].z < corners[2].z)
        {
            g_boxHit.m_isHit = 1;
            g_boxHit.m_edge = 0;
            g_boxHit.m_place = inside[i];
            return 1;
        }
    }
    return 0;
}

// FUNCTION: SPEL 0x0047dd20
void TurnVector(Vector3* result, Vector3* vector, int angle)
{
    result->x = Cosine(angle) * vector->x - Sine(angle) * vector->z;
    result->y = 0.0f;
    result->z = Sine(angle) * vector->x + Cosine(angle) * vector->z;
}

// The corners of a box, turned by its angle. The y is not set. The brackets are needed for the same code.
// FUNCTION: SPEL 0x0047dd90
void GetTurnedCorners(Vector3* corners, Box* box)
{
    int angle = box->m_angle;
    float cosine = Cosine(angle);
    float sine = Sine(angle);
    corners[0].x = cosine * box->m_corners[0].x - sine * box->m_corners[0].z;
    corners[0].z = (sine * box->m_corners[0].x) + cosine * box->m_corners[0].z;
    corners[1].x = cosine * box->m_corners[1].x - sine * box->m_corners[1].z;
    corners[1].z = (sine * box->m_corners[1].x) + cosine * box->m_corners[1].z;
    corners[2].x = cosine * box->m_corners[2].x - sine * box->m_corners[2].z;
    corners[2].z = (sine * box->m_corners[2].x) + cosine * box->m_corners[2].z;
    corners[3].x = cosine * box->m_corners[3].x - sine * box->m_corners[3].z;
    corners[3].z = (sine * box->m_corners[3].x) + cosine * box->m_corners[3].z;
}

// FUNCTION: SPEL 0x0047de30
void TurnCorners(Vector3* corners, int angle)
{
    float sine = Sine(angle);
    float cosine = Cosine(angle);
    float x0 = corners[0].x;
    float z0 = corners[0].z;
    float x1 = corners[1].x;
    float z1 = corners[1].z;
    float x2 = corners[2].x;
    float z2 = corners[2].z;
    float x3 = corners[3].x;
    float z3 = corners[3].z;
    corners[0].x = cosine * x0 - sine * z0;
    corners[0].z = sine * x0 + cosine * z0;
    corners[1].x = cosine * x1 - sine * z1;
    corners[1].z = sine * x1 + cosine * z1;
    corners[2].x = cosine * x2 - sine * z2;
    corners[2].z = sine * x2 + cosine * z2;
    corners[3].x = cosine * x3 - sine * z3;
    corners[3].z = sine * x3 + cosine * z3;
}

// One step of the clipping of a line, after Liang and Barsky. It gives 0 when nothing is left.
// The form is a guess: with "else if" instead of the checks of isLeft, /Ob2 copies this into ClipLine, where the
// original calls it.
// FUNCTION: SPEL 0x0047df10
int ClipStep(float step, float distance, float* first, float* last)
{
    int isLeft = 1;
    if (step > 0.0f)
    {
        float part = distance / step;
        if (part > *last)
            isLeft = 0;
        if (isLeft)
        {
            if (part > *first)
                *first = part;
        }
    }
    else if (step < 0.0f)
    {
        float part = distance / step;
        if (part < *first)
            isLeft = 0;
        if (isLeft)
        {
            if (part < *last)
                *last = part;
        }
    }
    else if (distance > 0.0f)
    {
        isLeft = 0;
    }
    return isLeft;
}

// The edge that is nearest to a place in the box from low to high, or -1 for a place outside it. The original only has
// its code in ClipLine, twice; that it was a function is a guess.
inline int GetNearestEdge(const Vector3& place, const Vector3& low, const Vector3& high)
{
    float distances[4];
    distances[3] = place.x - low.x;
    distances[1] = high.x - place.x;
    distances[0] = place.z - low.z;
    distances[2] = high.z - place.z;
    if (distances[3] <= 0.0f || distances[1] <= 0.0f || distances[0] <= 0.0f || distances[2] <= 0.0f)
        return -1;
    float nearest = FLT_MAX;
    int nearestEdge = -1;
    for (int i = 0; i < 4; i++)
    {
        if (distances[i] < nearest)
        {
            nearest = distances[i];
            nearestEdge = i;
        }
    }
    return nearestEdge;
}

// The part of a line that lies before the box from low to high, from 0 to 1, and the edge where it
// comes in. It is 1 when the line does not come into the box.
// FUNCTION: SPEL 0x0047dfb0
float ClipLine(Vector3 from, Vector3 to, Vector3 low, Vector3 high, int* edge)
{
    float dx = to.x - from.x;
    float dz = to.z - from.z;
    if (dx == 0.0f && dz == 0.0f)
        return 1.0f;

    int edgeFrom = GetNearestEdge(from, low, high);
    if (edgeFrom != -1)
    {
        if (GetNearestEdge(to, low, high) != -1)
        {
            *edge = edgeFrom;
            return 0.0f;
        }
        return 1.0f;
    }

    float first = 0.0f;
    float last = 1.0f;
    float previous = 0.0f;
    if (!ClipStep(dx, low.x - from.x, &first, &last))
        return 1.0f;
    if (first != 0.0f)
    {
        *edge = 3;
        previous = first;
    }
    if (!ClipStep(-dx, from.x - high.x, &first, &last))
        return 1.0f;
    if (first != previous)
    {
        *edge = 1;
        previous = first;
    }
    if (!ClipStep(dz, low.z - from.z, &first, &last))
        return 1.0f;
    if (first != previous)
    {
        *edge = 0;
        previous = first;
    }
    if (!ClipStep(-dz, from.z - high.z, &first, &last))
        return 1.0f;
    if (first != previous)
        *edge = 2;
    if (first > 0.0f)
        return first;
    return 1.0f;
}

// The shortest part for the four corners, and which corner that is.
// FUNCTION: SPEL 0x0047e2d0
float ClipCorners(Vector3* inside, Vector3* corners, Vector3 step, int* corner, int* edge)
{
    float shortest = FLT_MAX;
    int shortestCorner = -1;
    int shortestEdge;
    Vector3 low;
    Vector3 high;
    low.x = corners[0].x;
    low.z = corners[0].z;
    high.x = corners[1].x;
    high.z = corners[2].z;
    for (int i = 0; i < 4; i++)
    {
        int lineEdge;
        float part = ClipLine(inside[i], inside[i] + step, low, high, &lineEdge);
        if (part < shortest)
        {
            shortest = part;
            shortestCorner = i;
            shortestEdge = lineEdge;
        }
    }
    if (shortest < 1.0f)
    {
        Log("clip min = %f col_point = %d col_edge = %d\n", shortest, shortestCorner, shortestEdge);
        *corner = shortestCorner;
        *edge = shortestEdge;
        return shortest;
    }
    Log("NO CLIP\n");
    *corner = -1;
    *edge = 0;
    return shortest;
}

// The direction that an edge of a box faces, turned by an angle.
// FUNCTION: SPEL 0x0047e440
void GetEdgeNormal(Vector3* normal, int edge, Box* box, int angle)
{
    int next = edge + 1;
    if (next >= 4)
        next = 0;
    Vector3 direction = box->m_corners[next] - box->m_corners[edge];
    float length = (float)sqrt(direction.x * direction.x + direction.z * direction.z);
    if (length == 0.0f)
        FatalError("%s[%d] : Division by zero\n", SOURCE, 1154);
    direction.x /= length;
    direction.z /= length;
    Vector3 turned;
    turned.x = Cosine(angle) * direction.x - Sine(angle) * direction.z;
    turned.z = Sine(angle) * direction.x + Cosine(angle) * direction.z;
    normal->x = turned.z;
    normal->y = 0.0f;
    normal->z = -turned.x;
}

// FUNCTION: SPEL 0x0047e540
bool IsObjectClear(int object)
{
    Box box;
    g_boxCount = 0;
    AddBoxesNear(object);
    GetObjectBox(object, &box);
    for (int i = 0; i < g_boxCount; i++)
    {
        if (HasCornerInside(&g_boxes[i], &box) == true)
            return false;
        if (HasCornerInside(&box, &g_boxes[i]) == true)
            return false;
        if (HasEdgeInside(&g_boxes[i], &box) == true)
            return false;
    }
    return true;
}

// Whether a corner of the other box lies in this one or on its edge.
// FUNCTION: SPEL 0x0047e5d0
bool HasCornerInside(Box* box, Box* other)
{
    Vector3 inside[4];
    Vector3 corners[4];
    corners[0] = box->m_corners[0];
    corners[1] = box->m_corners[1];
    corners[2] = box->m_corners[2];
    corners[3] = box->m_corners[3];
    GetTurnedCorners(inside, other);
    Vector3 offset = other->m_position - box->m_position;
    inside[0].x += offset.x;
    inside[1].x += offset.x;
    inside[2].x += offset.x;
    inside[3].x += offset.x;
    inside[0].y += offset.y;
    inside[1].y += offset.y;
    inside[2].y += offset.y;
    inside[3].y += offset.y;
    inside[0].z += offset.z;
    inside[1].z += offset.z;
    inside[2].z += offset.z;
    inside[3].z += offset.z;
    TurnCorners(inside, -box->m_angle);

    for (int i = 0; i < 4; i++)
    {
        if (inside[i].x >= corners[0].x && inside[i].x <= corners[1].x && inside[i].z >= corners[0].z &&
            inside[i].z <= corners[2].z)
            return true;
    }
    return false;
}

// Whether an edge of the other box comes into this one.
// FUNCTION: SPEL 0x0047e740
bool HasEdgeInside(Box* box, Box* other)
{
    Vector3 inside[4];
    Vector3 corners[4];
    corners[0] = box->m_corners[0];
    corners[1] = box->m_corners[1];
    corners[2] = box->m_corners[2];
    corners[3] = box->m_corners[3];
    GetTurnedCorners(inside, other);
    Vector3 offset = other->m_position - box->m_position;
    inside[0].x += offset.x;
    inside[1].x += offset.x;
    inside[2].x += offset.x;
    inside[3].x += offset.x;
    inside[0].y += offset.y;
    inside[1].y += offset.y;
    inside[2].y += offset.y;
    inside[3].y += offset.y;
    inside[0].z += offset.z;
    inside[1].z += offset.z;
    inside[2].z += offset.z;
    inside[3].z += offset.z;
    TurnCorners(inside, -box->m_angle);

    Vector3 low;
    Vector3 high;
    low.x = corners[0].x;
    low.z = corners[0].z;
    high.x = corners[1].x;
    high.z = corners[2].z;
    for (int i = 0; i < 4; i++)
    {
        int edge;
        int next = i + 1;
        if (next >= 4)
            next = 0;
        if (ClipLine(inside[i], inside[next], low, high, &edge) < 1.0f)
            return true;
    }
    return false;
}

// SYNTHETIC: SPEL 0x0047e940
// $CRT_CPP_Initializer
