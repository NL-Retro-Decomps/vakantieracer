// The camera that the player turns around himself. These functions lie between cm_main.cpp and
// ev_cops.cpp, so the name of the file is a guess; the other names are ours.
#include <iostream>

#include "../dxdraw/inifile.h"
#include "../engine/camera.h"
#include "../engine/d3dutils.h"
#include "../engine/object3d.h"
#include "../engine/timing.h"
#include "cm_look.h"
#include "cm_main.h"
#include "controls.h"

// Whether g_lookPosition is seen from the object.
// GLOBAL: SPEL 0x004f65e8
int g_isLookingFromObject = 1;

// GLOBAL: SPEL 0x00519cc8
Vector3 g_lookPosition;

// GLOBAL: SPEL 0x00519cd4
int g_lookObjectType;

// FUNCTION: SPEL 0x004276c0
void StartLooking()
{
    int from = g_raceCameras.m_numbers[g_cameraKind];
    D3DMATRIX matrix = g_cameras[from].m_matrix;
    if (g_cameras[from].m_positionLockType > 0)
        g_lookObjectType = g_cameras[from].m_positionLockType;
    g_lookPosition = Vector3(0.0f, 0.0f, 0.0f);
    int to = g_raceCameras.m_numbers[LOOK_CAMERA];
    g_cameras[to].UnlockPosition();
    g_cameras[to].UnlockTarget();
    g_cameras[to].SetMatrix(matrix);
    g_cameras[to].SetPosition(g_cameras[from].m_position);
    g_cameras[to].m_isTilting = 1;
    g_cameras[to].Update();
    SetCameraKind(LOOK_CAMERA);
}

// Moves the camera with I, J, K, L, A and Z, and turns it with six other keys and the mouse. U lets it go
// along with the object or stand still, R reads its place from the settings and T writes it. The
// parentheses give the order of the original.
// FUNCTION: SPEL 0x004277e0
void HandleLooking()
{
    int number = g_raceCameras.m_numbers[g_cameraKind];
    if (IsKeyDown('U'))
    {
        while (IsKeyDown('U'))
        {
        }
        g_isLookingFromObject ^= 1;
        if (g_isLookingFromObject)
        {
            Vector3 place = g_cameras[number].m_position;
            g_lookPosition = place - g_objectTypes[g_lookObjectType].m_position;
        }
        else
            g_lookPosition = g_cameras[number].m_position;
    }
    Vector3 position = g_lookPosition;
    D3DMATRIX matrix = g_cameras[number].m_matrix;
    Vector3 right = GetAxisX(matrix);
    Vector3 up = GetAxisY(matrix);
    Vector3 ahead = GetAxisZ(matrix);
    Vector3 moved = position;
    D3DMATRIX rotation, turned;
    // Without use, also in the original.
    g_timing.GetElapsed();
    float step = g_lookMoveStep;
    int angle = (int)g_lookTurnStep;
    if (IsKeyDown('I'))
        moved = position + ahead * step;
    if (IsKeyDown('J'))
        moved = position + right * -step;
    if (IsKeyDown('K'))
        moved = position + ahead * -step;
    if (IsKeyDown('L'))
        moved = position + right * step;
    if (IsKeyDown('A'))
        moved = position + up * step;
    if (IsKeyDown('Z'))
        moved = position + up * -step;
    if (IsKeyDown(VK_PRIOR))
    {
        rotation = RotateX(angle);
        turned = MultiplyMatrices(matrix, rotation);
        g_cameras[number].SetMatrix(turned);
    }
    if (IsKeyDown(VK_NEXT))
    {
        rotation = RotateX(-angle);
        turned = MultiplyMatrices(matrix, rotation);
        g_cameras[number].SetMatrix(turned);
    }
    if (IsKeyDown(VK_HOME))
    {
        rotation = RotateY(angle);
        turned = MultiplyMatrices(matrix, rotation);
        g_cameras[number].SetMatrix(turned);
    }
    if (IsKeyDown(VK_END))
    {
        rotation = RotateY(-angle);
        turned = MultiplyMatrices(matrix, rotation);
        g_cameras[number].SetMatrix(turned);
    }
    if (IsKeyDown(VK_INSERT))
    {
        rotation = RotateZ(angle);
        turned = MultiplyMatrices(matrix, rotation);
        g_cameras[number].SetMatrix(turned);
    }
    if (IsKeyDown(VK_DELETE))
    {
        rotation = RotateZ(-angle);
        turned = MultiplyMatrices(matrix, rotation);
        g_cameras[number].SetMatrix(turned);
    }
    Vector3 movement = GetControls()->m_mouse.GetMovement();
    movement.x = (g_timing.GetElapsed() * 3000.0f) * movement.x;
    movement.y = (g_timing.GetElapsed() * 1400.0f) * movement.y;
    if (movement.x != 0.0f || movement.y != 0.0f)
    {
        D3DMATRIX pitch = RotateX((int)movement.y);
        D3DMATRIX yaw = RotateY((int)-movement.x);
        turned = MultiplyMatrices(pitch, yaw);
        turned = MultiplyMatrices(matrix, turned);
        g_cameras[number].SetMatrix(turned);
    }
    g_lookPosition = moved;
    if (g_isLookingFromObject)
        g_cameras[number].SetPosition(moved + g_objectTypes[g_lookObjectType].m_position);
    else
        g_cameras[number].SetPosition(moved);
    if (IsKeyDown('R'))
    {
        turned = ReadCameraMatrix();
        moved.x = turned._41;
        moved.y = turned._42;
        moved.z = turned._43;
        turned._41 = 0.0f;
        turned._42 = 0.0f;
        turned._43 = 0.0f;
        if (g_isLookingFromObject)
            g_lookPosition = moved - g_objectTypes[g_lookObjectType].m_position;
        else
            g_lookPosition = moved;
        g_cameras[number].SetMatrix(turned);
        g_cameras[number].SetPosition(moved);
    }
    if (IsKeyDown('T'))
    {
        turned = g_cameras[number].m_matrix;
        moved = g_cameras[number].m_position;
        turned._41 = moved.x;
        turned._42 = moved.y;
        turned._43 = moved.z;
        WriteCameraMatrix(turned);
    }
}

// SYNTHETIC: SPEL 0x00428270
// $CRT_CPP_Initializer
