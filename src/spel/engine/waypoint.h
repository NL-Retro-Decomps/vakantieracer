// The waypoints that the computer's cars follow, and the pieces of road they lie on. Names are ours.
#ifndef WAYPOINT_H
#define WAYPOINT_H

#include <stdio.h>

#include "../t_array.h"
#include "vector.h"

struct Waypoint
{
    Waypoint();
    ~Waypoint() {}

    int GetObject(int index);
    void AddObject(int object);
    void RemoveObject(int object);

    int m_flags;
    int m_type;
    Vector3 m_position;
    int m_ahead;
    int m_right;
    int m_left;
    int m_behind; // the waypoint behind this one, or -1
    int m_objectCount;
    int m_objects[10];
};

// The planes that the triangles of a chunk lie in: the direction that each one faces, and its distance from
// the origin along that direction.
template <int COUNT>
struct TrianglePlanes
{
    Vector3 m_normals[COUNT];
    float m_distances[COUNT];
};

struct Triangle;

struct Chunk
{
    Chunk();
    ~Chunk() {}

    void Load(FILE* file);
    float GetHeight(float x, float z);
    void CalcMatrix();
    void LoadPlanes(FILE* file);
    void AddPlanes(int* roads, int roadCount, int* lands, int landCount, int* extras, int extraCount, int* rails,
                   int railCount); // 0x00478c00
    void SetDirection(Vector3* previous, Vector3* next);
    void FindTriangle(Vector3 position, int* index, int* kind, int* triangle);
    float GetTriangleHeight(Vector3 position, int kind, int triangle);
    unsigned int GetColor(int kind, int index);
    int GetTriangleCount(int kind);
    bool GetTriangle(int triangle, int kind, Triangle* result);

    Vector3* GetNormal(int kind, int triangle);
    float GetDistance(int kind, int triangle);

    // The part of the four meshes of the road that belongs to this chunk.
    int m_firstRoadIndex;
    int m_lastRoadIndex;
    int m_firstLandIndex;
    int m_lastLandIndex;
    int m_firstRailIndex;
    int m_lastRailIndex;
    int m_firstExtraIndex;
    int m_lastExtraIndex;
    int m_isLoaded;
    Vector3 m_position;
    Vector3 m_side;
    Vector3 m_normal;
    Vector3 m_direction;
    int m_pitch; // in steps of the table of sines, like the angle
    int m_angle;
    // From m_side, m_normal and m_direction, but each row has one number three times. Nothing uses it.
    D3DMATRIX m_axesMatrix;
    D3DMATRIX m_matrix;
    float m_distance; // of the plane through the position
    int m_railCount;
    int m_laneCount;
    int m_oppositeLaneCount;
    int m_triggers[2]; // for cars along the chunks, and for those against them
    int m_rails[12];
    int m_lanes[12]; // the first waypoint of each lane
    int m_oppositeLanes[12];
    TrianglePlanes<32> m_roadPlanes;
    TrianglePlanes<48> m_landPlanes;
    TrianglePlanes<24> m_railPlanes;
    TrianglePlanes<24> m_extraPlanes;
};

extern T_ARRAY<Waypoint> g_waypointArray; // 0x00565aa0
extern T_ARRAY<Chunk> g_chunkArray;       // 0x00565ae8

// An operator of the array instead of these does not give the code of the original.
#define g_waypoints g_waypointArray.m_items
#define g_waypointCount g_waypointArray.m_count
#define g_chunks g_chunkArray.m_items
#define g_chunkCount g_chunkArray.m_count

void AllocateChunks(int count);
int LoadChunk(FILE* file, FILE* planeFile);
void FindGroundTriangle(int* chunk, int range, Vector3 position, int* index, int* kind, int* triangle);

#endif
