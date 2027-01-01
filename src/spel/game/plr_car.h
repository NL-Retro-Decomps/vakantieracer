// The player's car. Defined in plr_car.cpp; the names are ours.
#ifndef PLR_CAR_H
#define PLR_CAR_H

#include "../engine/vector.h"

// Copies of the position and the speed of the player's object.
struct PlayerMotion
{
    Vector3 m_position;
    Vector3 m_velocity;
};

extern float g_steer;        // 0x0054ce18: from -100 to 100
extern float g_throttle;     // 0x0054ce1c: to 100
extern int g_handbrake;      // 0x0054cfb8
extern int g_turbo;          // 0x0054cfbc
extern int g_brake;          // 0x0054cfc8: to 100
extern int g_brakeLight;     // 0x0054cfcc
extern int g_playerObject;   // 0x0054cff0
extern int g_playerCar;      // 0x0054cff4
extern int g_playerSpeed; // 0x0054cffc
extern int g_playerChunk;    // 0x0054d014
extern PlayerMotion g_playerMotion; // 0x0054d018, in plr_main.cpp
extern int g_isAtZeroChunk;  // 0x0054d048
extern float g_timeSinceChase; // 0x0054d050
extern int g_engineLevel;    // 0x0054d0a0
extern int g_tyreLevel;      // 0x0054d0a4
extern int g_turboLevel;     // 0x0054d0a8
extern int g_absLevel;       // 0x0054d0ac
extern int g_gearboxLevel;   // 0x0054d0b0
extern int g_injectionLevel; // 0x0054d0b4

extern float g_hitForce; // 0x00565b58, in obj_phys.cpp: how hard the last hit was

void UseTurbo(int object, int on);
int mesh_damage_collision_func(int object);

#endif
