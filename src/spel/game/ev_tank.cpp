// The fuel station, where the car is repaired. Original file: RED\Game\prog\ev_tank.cpp. The ones
// before 0x0042a380 lie between ev_main.cpp and it, so for these the file is a guess. The names
// are ours. Nothing calls InitTank, UpdateTank and EndTank.
//
// FatalError gets the path and the line of the original source, so they are written out here.
#include "../dxdraw/initlib.h"
#include "../engine/camera.h"
#include "../engine/math3d.h"
#include "../engine/object.h"
#include "../engine/timing.h"
#include "cm_main.h"
#include "cm_plr.h"
#include "events.h"
#include "gm_clock.h"
#include "plr_car.h"
#include "plr_main.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\ev_tank.cpp"

struct Tank
{
    int m_oldCamera;        // the kind of camera before the visit
    Vector3 m_points[100];  // the way of the camera
    char m_unk0x4b4[0x4b8 - 0x4b4];
    float m_heightStep;
    char m_unk0x4bc[0x4c4 - 0x4bc];
    float m_angleStep;
    char m_unk0x4c8[0x4cc - 0x4c8];
    float m_distance;
    int m_pointCount;
    int m_point;
    int m_state;            // 0 while the camera moves away, 1 during the repair, 2 while it comes back
    int m_wasVisible;
    char m_unk0x4e0[0x4e4 - 0x4e0];
    int m_oldView;
};

// GLOBAL: SPEL 0x0051a2b0
Tank g_tank;

void FUN_0043b070(); // empty
void FUN_0043b090(); // empty

extern int g_canPlayerMove; // 0x0054d034

// Makes the way of the camera: round the car, higher and further away with each point.
// FUNCTION: SPEL 0x00429fd0
void MakeTankPoints()
{
    int camera = g_raceCameras.m_numbers[g_tank.m_oldCamera];
    g_cameras[camera].Update();
    Vector3 offset;
    if (g_cameras[camera].m_position_lock)
        offset = g_cameras[camera].GetPositionLockOffset();
    else
    {
        offset.x = 0.0f;
        offset.y = 0.0f;
        offset.z = -1.0f;
    }
    int angle = (int)((atan2(offset.z, offset.x) - PI * 0.5f) * g_sineScale / TWO_PI) + 1024;
    Vector3 point;
    point.y = offset.y;
    for (int i = 0; i < g_tank.m_pointCount; i++)
    {
        point.x = Cosine(angle) * g_tank.m_distance;
        point.z = Sine(angle) * g_tank.m_distance;
        point.y += g_tank.m_heightStep;
        angle -= (int)g_tank.m_angleStep;
        g_tank.m_distance += 2.0f;
        g_tank.m_points[i] = point;
    }
}

// FUNCTION: SPEL 0x0042a120
void InitTank()
{
    Vector3 offset;

    g_tank.m_oldView = g_view;
    SetView(1);
    g_tank.m_oldCamera = g_cameraKind;
    int camera = g_raceCameras.m_numbers[TANK_CAMERA];
    if (g_cameras[g_raceCameras.m_numbers[g_tank.m_oldCamera]].m_position_lock)
        offset = g_cameras[g_raceCameras.m_numbers[g_tank.m_oldCamera]].GetPositionLockOffset();
    else
    {
        offset.x = 0.0f;
        offset.y = 0.0f;
        offset.z = 0.0f;
    }
    int type = g_objects[g_playerObject].m_type;
    g_cameras[camera].LockTarget(type, Vector3(0.0f, 20.0f, 0.0f));
    g_cameras[camera].LockPosition(type, offset);

    g_tank.m_distance = (float)sqrt(offset.x * offset.x + offset.z * offset.z);
    g_tank.m_pointCount = (int)(2.0f / g_timing.GetElapsed());
    g_tank.m_angleStep = (float)(1800 / g_tank.m_pointCount);
    if (g_objects[g_playerObject].m_previousChunk > g_objects[g_playerObject].m_chunk)
        g_tank.m_angleStep = -g_tank.m_angleStep;
    if (g_playerSpeed < 0)
        g_tank.m_angleStep = -g_tank.m_angleStep;
    g_tank.m_heightStep = 20.0f / g_tank.m_pointCount;
    g_tank.m_point = 0;
    g_cameras[camera].Update();
    MakeTankPoints();
    SetCameraKind(TANK_CAMERA);
    g_tank.m_state = 0;
    g_tank.m_wasVisible = g_objects[g_playerObject].m_isVisible;
    g_objects[g_playerObject].m_isVisible = 1;
    CreateTimer(2, 200, 1);
}

// FUNCTION: SPEL 0x0042a340
void StartTankRepair()
{
    FUN_0043b090();
    g_tank.m_state = 1;
    ResetTimer(2);
    g_tank.m_point = g_tank.m_pointCount - 1;
    if (g_turboLevel)
        SetTurboAmount(100);
}

// FUNCTION: SPEL 0x0042a380
int UpdateTank()
{
    int camera = g_raceCameras.m_numbers[TANK_CAMERA];
    switch (g_tank.m_state)
    {
    case 0:
        g_cameras[camera].SetPositionLockOffset(g_tank.m_points[g_tank.m_point]);
        g_tank.m_point++;
        if (g_tank.m_point >= g_tank.m_pointCount)
            StartTankRepair();
        break;
    case 1:
        if (g_playerDamage > 0)
        {
            if (IsTimerExpired(2))
            {
                SubtractPlayerDamage(10);
                SetTimerLimit(2, 200);
            }
        }
        else
            g_tank.m_state = 2;
        break;
    case 2:
        g_cameras[camera].SetPositionLockOffset(g_tank.m_points[g_tank.m_point]);
        g_tank.m_point -= 2;
        if (g_tank.m_point < 0)
            return 1;
        break;
    case 3:
        break;
    default:
        FatalError("%s (%d) Illegal mode for fuel station: %d", SOURCE, 297, g_tank.m_state);
        break;
    }
    return 0;
}

// Gives the player the old view back.
// FUNCTION: SPEL 0x0042a4c0
void EndTank()
{
    FUN_0043b070();
    g_objects[g_playerObject].m_isVisible = g_tank.m_wasVisible;
    g_canPlayerMove = 1;
    SetGameState(0);
    SetView(g_tank.m_oldView);
    SetCameraKind(g_tank.m_oldCamera);
}

// SYNTHETIC: SPEL 0x0042a510
// $CRT_CPP_Initializer
