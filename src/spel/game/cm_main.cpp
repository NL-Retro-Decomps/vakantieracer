// The cameras of the race. Original file: RED\Game\prog\cm_main.cpp. The functions before 0x004259c0
// lie between car_whl.cpp and it, and those from 0x00426000 on between it and ev_cops.cpp, so for
// these the file is a guess. The names with underscores are in the messages of the program, which
// call SetCameraKind change_active_camera; the others are ours.
//
// FatalError gets the path and the line of the original source, so they are written out here.
#include <iostream>

// GLOBAL: SPEL 0x00519c51
// _Ios_init

// GLOBAL: SPEL 0x00519c50
// _Wios_init

#include <stdio.h>
#include <string.h>

#include "../dxdraw/inifile.h"
#include "../dxdraw/initlib.h"
#include "../engine/camera.h"
#include "../engine/d3dev.h"
#include "../engine/d3dutils.h"
#include "../engine/math3d.h"
#include "../engine/mesh.h"
#include "../engine/object.h"
#include "../engine/rd_main.h"
#include "../engine/timing.h"
#include "car_whl.h"
#include "cm_look.h"
#include "cm_main.h"
#include "cm_plr.h"
#include "controls.h"
#include "gm_config.h"
#include "plr_car.h"
#include "settings.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\cm_main.cpp"

void TurnVector(Vector3* result, Vector3* vector, int angle); // 0x0047dd20
void MoveSky(float turn);                                     // 0x00432330

// GLOBAL: SPEL 0x004f6078
float g_cameraMoveStep = 0.5f;

// GLOBAL: SPEL 0x004f607c
float g_cameraZoomStep = 0.1f;

// GLOBAL: SPEL 0x004f6080
float g_lookMoveStep = 0.5f;

// GLOBAL: SPEL 0x004f6084
float g_lookTurnStep = 0.1f;

// The view before the player looked back.
// GLOBAL: SPEL 0x004f6088
int g_viewBefore = 1;

// The object that the cockpit camera of the AI and the temporary camera follow. Nothing sets it; the name is likely.
// GLOBAL: SPEL 0x00516cc8
int g_aiCameraObject = 0;

// GLOBAL: SPEL 0x00519c58
RaceCameras g_raceCameras = {0};

// GLOBAL: SPEL 0x00519ca8
int g_cameraKind = 0;

// GLOBAL: SPEL 0x00519cac
int g_cameraChunk = 0;

// FUNCTION: SPEL 0x00425940
void init_any_camera(int index)
{
    g_raceCameras.m_numbers[index] = AddCamera();
}

// FUNCTION: SPEL 0x00425960
void InitLookCamera(int index)
{
    g_raceCameras.m_numbers[index] = AddCamera();
}

// FUNCTION: SPEL 0x00425980
void init_start_camera(int index)
{
    g_raceCameras.m_numbers[index] = AddCamera();
}

// FUNCTION: SPEL 0x004259a0
void init_tankstation_camera(int index)
{
    g_raceCameras.m_numbers[index] = AddCamera();
}

// FUNCTION: SPEL 0x004259c0
Vector3 ReadCameraOffset()
{
    Vector3 offset;
    char key[32];
    char text[200];

    set_ini_filename(g_configFiles.Find("Game Settings")->c_str());
    sprintf(key, "%d", 4);
    read_ini_string_setting("CAMS", key, text, 199);
    if (strlen(text) == 0)
        FatalError(" %s(%d) : No (valid) ini settings for Cameras ", SOURCE, 103);
    if (get_ini_arguments_online(text, 0) != 3)
        FatalError("%s(%d) : Not the right number of args for cameras", SOURCE, 112);
    ReadFloatArgument(0, &offset.x);
    ReadFloatArgument(1, &offset.y);
    ReadFloatArgument(2, &offset.z);
    return offset;
}

// FUNCTION: SPEL 0x00425ab0
void WriteCameraOffset(Vector3 offset)
{
    char key[32];
    char text[200];

    set_ini_filename(g_configFiles.Find("Game Settings")->c_str());
    sprintf(key, "%d", 4);
    sprintf(text, "%f,%f,%f", offset.x, offset.y, offset.z);
    write_ini_string_setting("CAMS", key, text);
}

// FUNCTION: SPEL 0x00425b40
D3DMATRIX ReadCameraMatrix()
{
    D3DMATRIX matrix;
    char key[32];
    char text[200];

    set_ini_filename(g_configFiles.Find("Game Settings")->c_str());
    sprintf(key, "%d", 5);
    read_ini_string_setting("CAMS", key, text, 199);
    if (strlen(text) == 0)
        FatalError(" %s(%d) : No (valid) ini settings for Cameras ", SOURCE, 151);
    if (get_ini_arguments_online(text, 0) != 4)
        FatalError("%s(%d) : Not the right number of args for cameras", SOURCE, 160);
    ReadFloatArgument(0, &matrix._11);
    ReadFloatArgument(1, &matrix._12);
    ReadFloatArgument(2, &matrix._13);
    ReadFloatArgument(3, &matrix._14);
    sprintf(key, "%d", 6);
    read_ini_string_setting("CAMS", key, text, 199);
    get_ini_arguments_online(text, 0);
    ReadFloatArgument(0, &matrix._21);
    ReadFloatArgument(1, &matrix._22);
    ReadFloatArgument(2, &matrix._23);
    ReadFloatArgument(3, &matrix._24);
    sprintf(key, "%d", 7);
    read_ini_string_setting("CAMS", key, text, 199);
    get_ini_arguments_online(text, 0);
    ReadFloatArgument(0, &matrix._31);
    ReadFloatArgument(1, &matrix._32);
    ReadFloatArgument(2, &matrix._33);
    ReadFloatArgument(3, &matrix._34);
    sprintf(key, "%d", 8);
    read_ini_string_setting("CAMS", key, text, 199);
    get_ini_arguments_online(text, 0);
    ReadFloatArgument(0, &matrix._41);
    ReadFloatArgument(1, &matrix._42);
    ReadFloatArgument(2, &matrix._43);
    ReadFloatArgument(3, &matrix._44);
    return matrix;
}

// FUNCTION: SPEL 0x00425d90
void WriteCameraMatrix(D3DMATRIX matrix)
{
    char key[32];
    char text[200];

    set_ini_filename(g_configFiles.Find("Game Settings")->c_str());
    sprintf(key, "%d", 5);
    sprintf(text, "%f,%f,%f,%f", matrix._11, matrix._12, matrix._13, matrix._14);
    write_ini_string_setting("CAMS", key, text);
    sprintf(key, "%d", 6);
    sprintf(text, "%f,%f,%f,%f", matrix._21, matrix._22, matrix._23, matrix._24);
    write_ini_string_setting("CAMS", key, text);
    sprintf(key, "%d", 7);
    sprintf(text, "%f,%f,%f,%f", matrix._31, matrix._32, matrix._33, matrix._34);
    write_ini_string_setting("CAMS", key, text);
    sprintf(key, "%d", 8);
    sprintf(text, "%f,%f,%f,%f", matrix._41, matrix._42, matrix._43, matrix._44);
    write_ini_string_setting("CAMS", key, text);
}

// FUNCTION: SPEL 0x00425f30
float ReadCameraSetting(int number)
{
    float setting;
    char key[32];
    char text[200];

    set_ini_filename(g_configFiles.Find("Game Settings")->c_str());
    sprintf(key, "%d", number);
    read_ini_string_setting("CAMS", key, text, 199);
    if (strlen(text) == 0)
        FatalError(" %s(%d) : No (valid) ini settings for Cameras ", SOURCE, 246);
    if (get_ini_arguments_online(text, 0) != 1)
        FatalError("%s(%d) : Not the right number of args for cameras", SOURCE, 255);
    ReadFloatArgument(0, &setting);
    return setting;
}

// FUNCTION: SPEL 0x00426000
void init_game_cameras()
{
    if (g_tweakMode)
    {
        g_cameraMoveStep = ReadCameraSetting(0);
        g_cameraZoomStep = ReadCameraSetting(1);
        g_lookMoveStep = ReadCameraSetting(2);
        g_lookTurnStep = ReadCameraSetting(3);
    }
    for (int i = 0; i < CAMERA_COUNT; i++)
    {
        g_raceCameras.m_numbers[i] = 0;
        g_raceCameras.m_chunks[i] = 1;
    }
    Log("Calling 'init_cameras'\n");
    AllocateCameras(CAMERA_COUNT);
    Log("Calling 'init_player_camera'\n");
    init_player_camera();
    Log("Calling 'init_start_camera'\n");
    init_start_camera(1);
    Log("Calling 'init_temp_camera'\n");
    init_temp_camera(8);
    Log("Calling 'init_ai_cockpit_camera'\n");
    init_ai_cockpit_camera(9);
    Log("Calling 'init_topview_camera'\n");
    init_topview_camera(3);
    Log("Calling 'init_tankstation_camera'\n");
    init_tankstation_camera(TANK_CAMERA);
    Log("Calling 'init_any_camera'\n");
    init_any_camera(ARREST_CAMERA);
    InitLookCamera(LOOK_CAMERA);
    Log("Calling 'add_camera'\n");
    g_raceCameras.m_numbers[FINISH_CAMERA] = AddCamera();
    Log("Calling 'change_active_camera'\n");
    SetCameraKind(0);
    Log("Exiting 'init_game_cameras'\n");
}

// FUNCTION: SPEL 0x00426120
void init_temp_camera(int index)
{
    if (index < 0 || index > CAMERA_COUNT)
        FatalError("(init_temp_camera) illegal camera index(%d) max. (%d)\n", index, CAMERA_COUNT);
    g_raceCameras.m_numbers[index] = AddCamera();
    g_cameras[g_raceCameras.m_numbers[index]].LockPosition(g_objects[g_aiCameraObject].m_type,
                                                           Vector3(0.0f, 30.0f, -90.0f));
    g_cameras[g_raceCameras.m_numbers[index]].LockTarget(g_objects[g_aiCameraObject].m_type, Vector3(0.0f, 0.0f, 0.0f));
}

// FUNCTION: SPEL 0x00426220
void init_ai_cockpit_camera(int index)
{
    if (index < 0 || index > CAMERA_COUNT)
        FatalError("(init_ai_cockpit_camera) illegal camera index(%d) max. (%d)\n", index, CAMERA_COUNT);
    g_raceCameras.m_numbers[index] = AddCamera();
    g_cameras[g_raceCameras.m_numbers[index]].LockPosition(g_objects[g_aiCameraObject].m_type,
                                                           Vector3(0.0f, 13.5f, 0.0f));
}

// FUNCTION: SPEL 0x004262c0
void init_topview_camera(int index)
{
    if (index < 0 || index > CAMERA_COUNT)
        FatalError("(init_topview_camera) illegal camera index(%d) max. (%d)\n", index, CAMERA_COUNT);
    g_raceCameras.m_numbers[index] = AddCamera();
    Vector3 position = g_objectTypes[g_objects[g_playerObject].m_type].m_position;
    position.y += 15.0f;
    g_cameras[g_raceCameras.m_numbers[index]].SetPosition(position);
    g_cameras[g_raceCameras.m_numbers[index]].LockPosition(g_objects[g_playerObject].m_type,
                                                           Vector3(100.0f, 15.0f, 0.0f));
    g_cameras[g_raceCameras.m_numbers[index]].LockTarget(g_objects[g_playerObject].m_type, Vector3(0.0f, 15.0f, 0.0f));
}

// FUNCTION: SPEL 0x00426430
void SetCameraKind(int kind)
{
    if (kind < 0 || kind > CAMERA_COUNT)
        FatalError("(change_active_camera) illegal camera index(%d) max. (%d)\n", kind, CAMERA_COUNT);
    switch (kind)
    {
    case 0:
        g_cameraKind = 0;
        g_cameraChunk = g_objects[g_cameraObject].m_chunk;
        g_raceCameras.m_chunks[0] = g_objects[g_cameraObject].m_chunk;
        break;
    case 1:
        g_cameraKind = 1;
        g_raceCameras.m_chunks[1] = g_objects[g_cameraObject].m_chunk;
        break;
    case 8:
        g_cameraKind = 8;
        g_cameraChunk = g_objects[g_cameraObject].m_chunk;
        g_raceCameras.m_chunks[8] = g_objects[g_cameraObject].m_chunk;
        break;
    case 3:
        g_cameraKind = 3;
        g_cameraChunk = g_objects[g_cameraObject].m_chunk;
        g_raceCameras.m_chunks[3] = g_objects[g_cameraObject].m_chunk;
        break;
    case TANK_CAMERA:
        g_cameraKind = TANK_CAMERA;
        g_cameraChunk = g_objects[g_cameraObject].m_chunk;
        g_raceCameras.m_chunks[TANK_CAMERA] = g_objects[g_cameraObject].m_chunk;
        break;
    case FINISH_CAMERA:
        g_cameraKind = FINISH_CAMERA;
        g_cameraChunk = g_objects[g_cameraObject].m_chunk;
        g_raceCameras.m_chunks[FINISH_CAMERA] = g_objects[g_cameraObject].m_chunk;
        g_cameras[g_raceCameras.m_numbers[FINISH_CAMERA]].m_isTilting = 0;
        break;
    case 9:
        g_cameraKind = 9;
        g_cameraChunk = g_objects[g_cameraObject].m_chunk;
        g_raceCameras.m_chunks[9] = g_objects[g_cameraObject].m_chunk;
        break;
    case ARREST_CAMERA:
        g_cameraKind = ARREST_CAMERA;
        g_cameraChunk = g_objects[g_cameraObject].m_chunk;
        g_raceCameras.m_chunks[ARREST_CAMERA] = g_objects[g_cameraObject].m_chunk;
        break;
    case LOOK_CAMERA:
        g_cameraKind = LOOK_CAMERA;
        g_cameraChunk = g_objects[g_cameraObject].m_chunk;
        g_raceCameras.m_chunks[LOOK_CAMERA] = g_objects[g_cameraObject].m_chunk;
        break;
    default:
        g_cameraKind = 0;
        break;
    }
}

// The keys for the views, the updating of the camera and the matrix for Direct3D; the sky moves along. In
// the tweak mode the keys and the mouse also change how the camera stands behind the car. The
// parentheses give the order of the original.
// FUNCTION: SPEL 0x00426690
void HandleRaceCamera()
{
    if (IsKeyDown('1') && !g_gameState)
        SetView(3);
    if (IsKeyDown('2') && !g_gameState)
        SetView(g_playerCar + 5);
    if (!g_gameState)
    {
        if (IsKeyDown('3'))
        {
            if (GetView() != 4)
            {
                g_viewBefore = GetView();
                SetView(4);
            }
        }
        else if (GetView() == 4)
            SetView(g_viewBefore);
    }
    if (IsKeyDown('4') && !g_gameState)
        SetView(0);
    if (IsKeyDown('5') && !g_gameState)
        SetView(5);
    if (IsKeyDown('6') && !g_gameState)
        SetView(6);
    if (IsKeyDown('7') && !g_gameState)
        SetView(7);
    if (IsKeyDown('8') && !g_gameState)
        SetView(8);
    if (IsKeyDown('9') && !g_gameState)
        SetView(9);
    if (IsKeyDown('0') && !g_gameState)
        SetView(10);
    if (g_tweakMode)
    {
        if (IsKeyDown('U') && !g_gameState)
            SetView(12);
        // The tweak mode is asked for twice, also in the original.
        if (g_raceCameras.m_numbers[g_cameraKind] != LOOK_CAMERA && !g_gameState && g_tweakMode)
        {
            Vector3 movement = GetControls()->m_mouse.GetMovement();
            movement.x *= (g_timing.GetElapsed() * 3000.0f);
            movement.y *= ((g_timing.GetElapsed()) * 1400.0f);
            Vector3 offset = g_cameras[g_raceCameras.m_numbers[g_cameraKind]].GetPositionLockOffset();
            float y = movement.y + offset.y;
            Vector3 turned;
            TurnVector(&turned, &offset, (int)movement.x);
            turned.y = y;
            if (IsKeyDown('I'))
                turned *= g_cameraZoomStep + 1.0f;
            if (IsKeyDown('K'))
                turned *= 1.0f - g_cameraZoomStep;
            if (IsKeyDown('J'))
                turned.x -= g_cameraMoveStep;
            if (IsKeyDown('L'))
                turned.x += g_cameraMoveStep;
            if (IsKeyDown('A'))
                turned.y += g_cameraMoveStep;
            if (IsKeyDown('Z'))
                turned.y -= g_cameraMoveStep;
            if (IsKeyDown('R'))
                turned = ReadCameraOffset();
            if (IsKeyDown('T'))
                WriteCameraOffset(turned);
            g_cameras[g_raceCameras.m_numbers[g_cameraKind]].SetPositionLockOffset(turned);
        }
    }
    if (g_raceCameras.m_numbers[g_cameraKind] == LOOK_CAMERA)
        HandleLooking();
    // The code reads m_numbers again behind it, so the number of the chunk goes through a pointer.
    int* chunks = g_raceCameras.m_chunks;
    chunks[g_cameraKind] = g_cameraChunk =
        g_road.FindChunk(g_raceCameras.m_chunks[g_cameraKind],
                         g_cameras[g_raceCameras.m_numbers[g_cameraKind]].m_position);
    g_cameras[g_raceCameras.m_numbers[g_cameraKind]].Update();
    Camera& camera = g_cameras[g_raceCameras.m_numbers[g_cameraKind]];
    D3DMATRIX view;
    if (g_isTransformedHere)
        view = GetScreenViewMatrix(camera.m_position, camera.m_target, camera.m_up);
    else
        view = GetViewMatrix(camera.m_position, camera.m_target, camera.m_up, 0.0f);
    g_d3dDevice.SetView(view);
    Vector3 direction = g_cameras[g_raceCameras.m_numbers[g_cameraKind]].m_target -
                        g_cameras[g_raceCameras.m_numbers[g_cameraKind]].m_position;
    float length = sqrt(direction.x * direction.x + (direction.z * direction.z));
    direction.x = direction.x / length;
    direction.z = direction.z / length;
    MoveSky(Cosine(((float)atan2(direction.z, direction.x) - PI * 0.5f) * g_sineScale / TWO_PI));
}

// SYNTHETIC: SPEL 0x00426ca0
// $CRT_CPP_Initializer
