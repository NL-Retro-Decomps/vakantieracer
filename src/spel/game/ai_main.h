// The AI that ai_main.CPP drives along the waypoints. The types have the names that the program's
// messages give them; the names of the members are ours, some after those messages.
#ifndef AI_MAIN_H
#define AI_MAIN_H

#include "../t_array.h"

const int BEHAVIOR_COUNT = 16;

struct t_ai_behavior
{
    int m_waypointCount; // how many waypoints further it looks
    float m_range;       // how close it comes to a waypoint before it goes on to the next one
    float m_brakeSpeed;  // how much a turn slows it down
    float m_steering;    // how much it steers to its waypoint
    float m_acceleration;
    float m_topSpeed;
    float m_deceleration;
    float m_unk0x1c;
    float m_unk0x20;
    float m_unk0x24;
    float m_unk0x28;
};

struct t_ai_state
{
    int m_waypoint;
    int m_previousWaypoint;
    int m_state;
    float m_waypointTime; // since the change to m_waypoint
    int m_unk0x10;
    int m_chosenLane;
    float m_maxSpeed; // that is allowed here
    float m_chosenSpeed;
    int m_unk0x20;
    int m_behavior;
    char m_unk0x28[0x2c - 0x28];
    int m_hasCollided;
    float m_collisionTime;
    int m_unk0x34;
    int m_unk0x38;
    int m_laneCount; // on its side of the road
    int m_unk0x40;
    int m_unk0x44;
    int m_sample; // that of the object at the start
    int m_unk0x4c;
    float m_recoveryTime;
    int m_unk0x54;
    int m_collisionCount; // -1 after too many
    float m_topSpeedFactor;
    int m_chunksDriven; // for the places in the race
    int m_chunk;
    int m_unk0x68;
};

extern T_ARRAY<t_ai_state> g_aiStates; // 0x005157c8

void InitAiStates(int count);                                 // 0x004070a0
void AddAi(int object, int behavior, int waypoint, int lane); // 0x00407d00

#endif
