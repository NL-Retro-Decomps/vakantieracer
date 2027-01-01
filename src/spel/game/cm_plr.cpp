// The view of the player during the race. These functions lie between cm_main.cpp and ev_cops.cpp, so
// the name of the file is a guess. init_player_camera is in the messages of the program, the other
// names are ours.
#include <iostream>

// GLOBAL: SPEL 0x00519cc1
// _Ios_init

// GLOBAL: SPEL 0x00519cc0
// _Wios_init

#include "../engine/camera.h"
#include "../engine/object.h"
#include "cm_look.h"
#include "cm_main.h"
#include "cm_plr.h"
#include "plr_car.h"

// GLOBAL: SPEL 0x004f65e0
int g_view = -1;

// The object that the camera of the race looks at.
// GLOBAL: SPEL 0x004f65e4
int g_cameraObject = -1;

// GLOBAL: SPEL 0x00519cb0
Vector3 g_cameraDampening(0.245f, 0.1f, 0.7f);

// FUNCTION: SPEL 0x00426d00
void init_player_camera()
{
    Vector3 offset, target;

    g_raceCameras.m_numbers[0] = AddCamera();
    g_cameraObject = g_playerObject;
    Vector3 position = g_objectTypes[g_objects[g_cameraObject].m_type].m_position;
    position.y += 15.0f;
    g_cameras[g_raceCameras.m_numbers[0]].SetPosition(position);
    offset = Vector3(0.0f, 20.0f, -150.0f);
    target = Vector3(0.0f, 10.0f, 0.0f);
    g_cameras[g_raceCameras.m_numbers[0]].LockPosition(g_objects[g_cameraObject].m_type, offset);
    g_cameras[g_raceCameras.m_numbers[0]].LockTarget(g_objects[g_cameraObject].m_type, target);
    g_cameras[g_raceCameras.m_numbers[0]].Update();
    g_cameras[g_raceCameras.m_numbers[0]].SetDampening(g_cameraDampening);
    g_cameras[g_raceCameras.m_numbers[0]].m_isTilting = 0;
    g_view = 1;
    SetView(1);
}

// FUNCTION: SPEL 0x00426ee0
void SetCameraObject(int object)
{
    Vector3 offset, target;

    g_cameraObject = object;
    g_cameras[g_raceCameras.m_numbers[0]].UnlockPosition();
    g_cameras[g_raceCameras.m_numbers[0]].UnlockTarget();
    Vector3 position = g_objectTypes[g_objects[g_cameraObject].m_type].m_position;
    position.y += 15.0f;
    g_cameras[g_raceCameras.m_numbers[0]].SetPosition(position);
    offset = Vector3(0.0f, 20.0f, -150.0f);
    target = Vector3(0.0f, 10.0f, 0.0f);
    g_cameras[g_raceCameras.m_numbers[0]].LockPosition(g_objects[g_cameraObject].m_type, offset);
    g_cameras[g_raceCameras.m_numbers[0]].LockTarget(g_objects[g_cameraObject].m_type, target);
    g_cameraChunk = g_objects[g_cameraObject].m_chunk;
    g_raceCameras.m_chunks[0] = g_objects[g_cameraObject].m_chunk;
    SetView(g_view);
}

// FUNCTION: SPEL 0x004270a0
int GetView()
{
    return g_view;
}

// FUNCTION: SPEL 0x004270b0
void SetView(int view)
{
    Vector3 offset(0.0f, 0.0f, 0.0f);
    Vector3 target(0.0f, 10.0f, 0.0f);

    g_view = view;
    switch (view)
    {
    case 0:
        offset.y = 38.0f;
        offset.z = -120.0f;
        g_cameras[g_raceCameras.m_numbers[0]].SetPositionLockOffset(offset);
        SetCameraKind(0);
        g_cameras[g_raceCameras.m_numbers[0]].m_isTilting = 0;
        g_cameras[g_raceCameras.m_numbers[0]].LockTarget(g_objects[g_cameraObject].m_type, target);
        g_objects[g_cameraObject].m_isVisible = 1;
        g_cameras[g_raceCameras.m_numbers[0]].SetDampening(g_cameraDampening);
        break;
    case 1:
        offset.y = 25.0f;
        offset.z = -60.0f;
        g_cameras[g_raceCameras.m_numbers[0]].LockPosition(g_objects[g_cameraObject].m_type, offset);
        SetCameraKind(0);
        g_cameras[g_raceCameras.m_numbers[0]].m_isTilting = 0;
        g_cameras[g_raceCameras.m_numbers[0]].LockTarget(g_objects[g_cameraObject].m_type, target);
        g_objects[g_cameraObject].m_isVisible = 1;
        g_cameras[g_raceCameras.m_numbers[0]].SetDampening(g_cameraDampening);
        break;
    case 2:
        offset.y = 38.0f;
        offset.z = -55.0f;
        g_cameras[g_raceCameras.m_numbers[0]].SetPositionLockOffset(offset);
        SetCameraKind(0);
        g_cameras[g_raceCameras.m_numbers[0]].m_isTilting = 0;
        g_cameras[g_raceCameras.m_numbers[0]].LockTarget(g_objects[g_cameraObject].m_type, target);
        g_objects[g_cameraObject].m_isVisible = 1;
        g_cameras[g_raceCameras.m_numbers[0]].SetDampening(g_cameraDampening);
        break;
    case 11:
        offset.y = 45.0f;
        offset.z = -55.0f;
        g_cameras[g_raceCameras.m_numbers[0]].SetPositionLockOffset(offset);
        SetCameraKind(0);
        g_cameras[g_raceCameras.m_numbers[0]].m_isTilting = 0;
        g_cameras[g_raceCameras.m_numbers[0]].LockTarget(g_objects[g_cameraObject].m_type, target);
        g_objects[g_cameraObject].m_isVisible = 1;
        g_cameras[g_raceCameras.m_numbers[0]].SetDampening(g_cameraDampening);
        break;
    case 3:
        offset.y = 15.5f;
        offset.z = -1.0f;
        g_cameras[g_raceCameras.m_numbers[0]].SetPositionLockOffset(offset);
        SetCameraKind(0);
        g_cameras[g_raceCameras.m_numbers[0]].m_isTilting = 1;
        g_cameras[g_raceCameras.m_numbers[0]].UnlockTarget();
        g_objects[g_cameraObject].m_isVisible = 0;
        g_cameras[g_raceCameras.m_numbers[0]].StopDampening();
        break;
    case 4:
        offset.y = 23.0f;
        offset.z = 65.0f;
        g_cameras[g_raceCameras.m_numbers[0]].SetPositionLockOffset(offset);
        SetCameraKind(0);
        g_cameras[g_raceCameras.m_numbers[0]].m_isTilting = 0;
        g_cameras[g_raceCameras.m_numbers[0]].LockTarget(g_objects[g_cameraObject].m_type, target);
        g_objects[g_cameraObject].m_isVisible = 1;
        break;
    case 5:
        offset.y = 38.0f;
        offset.z = -120.0f;
        g_cameras[g_raceCameras.m_numbers[0]].SetPositionLockOffset(offset);
        SetCameraKind(0);
        g_cameras[g_raceCameras.m_numbers[0]].m_isTilting = 0;
        g_cameras[g_raceCameras.m_numbers[0]].LockTarget(g_objects[g_cameraObject].m_type, target);
        g_objects[g_cameraObject].m_isVisible = 1;
        g_cameras[g_raceCameras.m_numbers[0]].SetDampening(g_cameraDampening);
        break;
    case 6:
        offset.y = 45.0f;
        offset.z = -85.0f;
        g_cameras[g_raceCameras.m_numbers[0]].SetPositionLockOffset(offset);
        SetCameraKind(0);
        g_cameras[g_raceCameras.m_numbers[0]].m_isTilting = 0;
        g_cameras[g_raceCameras.m_numbers[0]].LockTarget(g_objects[g_cameraObject].m_type, target);
        g_objects[g_cameraObject].m_isVisible = 1;
        g_cameras[g_raceCameras.m_numbers[0]].SetDampening(g_cameraDampening);
        break;
    case 7:
        offset.y = 38.0f;
        offset.z = -120.0f;
        g_cameras[g_raceCameras.m_numbers[0]].SetPositionLockOffset(offset);
        SetCameraKind(0);
        g_cameras[g_raceCameras.m_numbers[0]].m_isTilting = 0;
        g_cameras[g_raceCameras.m_numbers[0]].LockTarget(g_objects[g_cameraObject].m_type, target);
        g_objects[g_cameraObject].m_isVisible = 1;
        g_cameras[g_raceCameras.m_numbers[0]].SetDampening(g_cameraDampening);
        break;
    case 10:
        offset.y = 30.0f;
        offset.z = -60.0f;
        g_cameras[g_raceCameras.m_numbers[0]].LockPosition(g_objects[g_cameraObject].m_type, offset);
        SetCameraKind(0);
        g_cameras[g_raceCameras.m_numbers[0]].m_isTilting = 0;
        g_cameras[g_raceCameras.m_numbers[0]].LockTarget(g_objects[g_cameraObject].m_type, target);
        g_objects[g_cameraObject].m_isVisible = 1;
        g_cameras[g_raceCameras.m_numbers[0]].SetDampening(g_cameraDampening);
        break;
    case 9:
        offset.y = 38.0f;
        offset.z = -90.0f;
        g_cameras[g_raceCameras.m_numbers[0]].SetPositionLockOffset(offset);
        SetCameraKind(0);
        g_cameras[g_raceCameras.m_numbers[0]].m_isTilting = 0;
        g_cameras[g_raceCameras.m_numbers[0]].LockTarget(g_objects[g_cameraObject].m_type, target);
        g_objects[g_cameraObject].m_isVisible = 1;
        g_cameras[g_raceCameras.m_numbers[0]].SetDampening(g_cameraDampening);
        break;
    case 8:
        offset.y = 30.0f;
        offset.z = -60.0f;
        g_cameras[g_raceCameras.m_numbers[0]].LockPosition(g_objects[g_cameraObject].m_type, offset);
        SetCameraKind(0);
        g_cameras[g_raceCameras.m_numbers[0]].m_isTilting = 0;
        g_cameras[g_raceCameras.m_numbers[0]].LockTarget(g_objects[g_cameraObject].m_type, target);
        g_objects[g_cameraObject].m_isVisible = 1;
        g_cameras[g_raceCameras.m_numbers[0]].SetDampening(g_cameraDampening);
        break;
    case 12:
        StartLooking();
        break;
    default:
        break;
    }
}

// SYNTHETIC: SPEL 0x004275f0
// $CRT_CPP_Initializer
