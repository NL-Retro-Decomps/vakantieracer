// The race itself: its states, the pause and the drawing of a frame. Original file:
// RED\Game\prog\Gm_main.cpp. The functions before 0x00439c20 lie between gm_init.cpp and it, so for
// these the file is a guess. The names with underscores are from the messages of the program, the others
// are ours.
#include <iostream>

// GLOBAL: SPEL 0x0054cc67
// _Ios_init

// GLOBAL: SPEL 0x0054cc66
// _Wios_init

#include <windows.h>

#include "../dxdraw/clipblit.h"
#include "../dxdraw/font.h"
#include "../dxdraw/inifile.h"
#include "../dxdraw/initlib.h"
#include "../dxdraw/surface.h"
#include "../engine/camera.h"
#include "../engine/d3dev.h"
#include "../engine/d3dutils.h"
#include "../engine/math3d.h"
#include "../engine/obj_main.h"
#include "../engine/object.h"
#include "../engine/object3d.h"
#include "../engine/rd_main.h"
#include "../engine/timing.h"
#include "../engine/waypoint.h"
#include "../inputlib/cinputmanager.h"
#include "ai.h"
#include "ai_traf.h"
#include "car_data.h"
#include "car_race.h"
#include "car_whl.h"
#include "cm_main.h"
#include "cm_plr.h"
#include "controls.h"
#include "events.h"
#include "gfx_dome.h"
#include "gfx_flag.h"
#include "gfx_main.h"
#include "gfx_radr.h"
#include "gfx_skid.h"
#include "gm_body.h"
#include "gm_clock.h"
#include "overlay.h"
#include "plr_car.h"
#include "plr_main.h"
#include "raceconsole.h"
#include "settings.h"
#include "snd_main.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\Gm_main.cpp"

extern IDirectDraw2* g_directDraw2; // 0x0058b45c

int ClearViewport(int planes);             // 0x0048e110
void UpdateActions();                      // 0x00429dc0
void DrawSky();                            // 0x00432200
void DrawClouds();                         // 0x00433a60
void UpdateSlipping();                     // 0x0043a7c0
void UpdateActivePaths();                  // 0x0044d930
void StartPaths();                         // 0x0044d970
int SetLineVolume(int device, int volume); // 0x0049b820
int GetLineVolume(int device);             // 0x0049b8c0

// Not in par_main.h: CEmitter::DoUpdate stops matching when that has more names.
void UpdateParticleSystems(float time, D3DMATRIX matrix); // 0x00446d80
void DrawParticleSystems(D3DMATRIX matrix);               // 0x00446e60

void check_game_keys();
void render_game();
void ShowFrame();
int GetFirstVisibleChunk(int behind);

// The opponent that the camera follows, or the number of opponents for the player.
// GLOBAL: SPEL 0x0054cc68
int g_viewedOpponent = 0;

// The last second for which TIME_TICK was played.
// GLOBAL: SPEL 0x0054cc6c
int g_lastTick = 0;

// GLOBAL: SPEL 0x0054d034
int g_unk0x0054d034 = 0;

// Ends the race when the time to the next checkpoint is over.
// FUNCTION: SPEL 0x00438df0
void CheckTimeLeft()
{
    if (!g_stages[g_stage].m_isCity && !g_gameState)
    {
        if (IsTimerExpired(11))
        {
            g_gameOverCause = 1;
            SetGameState(6);
        }
        else
        {
            int seconds = GetTimer(11) / 1000;
            if (seconds < 6 && seconds != g_lastTick)
            {
                g_lastTick = seconds;
                PlaySample("TIME_TICK", 0);
            }
        }
    }
}

// FUNCTION: SPEL 0x00438e80
void CheckPlayerDamage()
{
    if (GetUnk0x0054cff8() >= 99 && !g_gameState)
    {
        g_gameOverCause = 0;
        SetGameState(6);
    }
}

// FUNCTION: SPEL 0x00438eb0
void WaitForKey()
{
    int isPressed = 0;
    while (IsKeyDown('P'))
        ;
    do
    {
        for (int key = 0; key < 256; key++)
        {
            if (IsKeyDown(key))
            {
                isPressed = 1;
                while (IsKeyDown(key))
                    ;
            }
        }
    } while (!isPressed);
}

// J or Y stops the race.
// FUNCTION: SPEL 0x00438f10
void AskToQuit()
{
    int quit = 0;
    while (IsKeyDown(VK_ESCAPE))
        ;
    while (!quit)
    {
        if (IsKeyDown('J') || IsKeyDown('Y'))
        {
            quit = 1;
            SetGameState(4);
        }
        if (IsKeyDown(VK_ESCAPE) || IsKeyDown('N'))
        {
            while (IsKeyDown(VK_ESCAPE))
                ;
            return;
        }
    }
}

// The time that the game waits does not count, and there is no sound.
// FUNCTION: SPEL 0x00438fa0
void HandlePause()
{
    int timers[3] = {0, 3, 11};
    int volume = GetLineVolume(4);
    SetLineVolume(4, 0);
    int i;
    for (i = 0; i < 3; i++)
        PauseTimer(timers[i]);
    PauseOpponentTimers();
    switch (g_unk0x0054cbca)
    {
    case 1:
        WaitForKey();
        break;
    case 2:
        AskToQuit();
        break;
    }
    g_overlay.m_state = OVERLAY_RACE;
    for (i = 0; i < 3; i++)
        ResumeTimer(timers[i]);
    ResumeOpponentTimers();
    SetLineVolume(4, volume);
    g_timing.Reset();
}

// Draws less far when there are fewer than 10 frames in a second.
// FUNCTION: SPEL 0x00439050
void AdaptVisibleChunks()
{
    if (g_gameState == 0)
    {
        int minimum = g_unk0x0054cbc2 ? 25 : 15;
        if (1.0f / g_timing.GetElapsed() < 10.0f && g_visibleChunks > minimum)
            g_visibleChunks--;
    }
}

// One step of the race.
// FUNCTION: SPEL 0x004390a0
void handle_game()
{
    Log("handle_game()\n");
    Log("calling -> gt_update_timer()\n");
    g_timing.Update();
    GetControls()->UpdateDevices();
    Log("calling -> rceng_handle_objects()\n");
    HandleObjects(g_objects[g_playerObject].m_chunk, g_visibleChunks * 2, g_playerObject);
    Log("calling -> ai_check_cars_outside_handling_range()\n");
    RecycleTraffic(g_playerObject);
    Log("calling -> handle_game_cameras()\n");
    HandleRaceCamera();
    UpdateListener();
    UpdateParticleSystems(g_timing.GetElapsed(), g_objectTypes[g_objects[g_playerObject].m_type].m_matrix);
    UpdateSlipping();
    MakeSkidMark(g_playerObject, g_skid);
    Log("calling -> check_game_keys()\n");
    check_game_keys();
    Log("calling -> render_game()\n");
    render_game();
    StepObjects(g_objects[g_playerObject].m_chunk, g_visibleChunks * 2, g_playerObject);
    StartPaths();
    UpdateActivePaths();
    Log("calling -> handle_game_actions()\n");
    UpdateActions();
    Log("calling -> check_player_damage()\n");
    CheckPlayerDamage();
    if (!g_overlayDisabled)
    {
        Log("calling -> draw_2d_display()\n");
        draw_2d_display();
    }
    RaceConsole::Get()->Update();
    Log("calling -> update_game_screen()\n");
    ShowFrame();
    AdaptVisibleChunks();
    if (g_unk0x0054cbca)
    {
        ShowFrame();
        ShowFrame();
        HandlePause();
        g_unk0x0054cbca = 0;
    }
    g_frame++;
    Log("end of handle_game()\n");
}

// 0 racing, 1 the intro, 3 finished, 6 game over, 8 arrested.
// FUNCTION: SPEL 0x00439280
void SetGameState(int state)
{
    g_gameState = state;
    switch (state)
    {
    case 1:
        g_unk0x0054cbb6 = 0;
        StartAction(2, InitIntro, UpdateIntro, EndIntro);
        break;
    case 2:
        g_unk0x0054cbb6 = 0;
        break;
    case 0:
        g_unk0x0054cbb6 = 0;
        g_unk0x0054cbb2 = 1;
        g_unk0x0054d034 = 1;
        g_overlay.m_state = OVERLAY_RACE;
        break;
    case 3:
        g_unk0x0054cbb6 = 1;
        StartAction(4, InitFinish, UpdateFinish, EndFinish);
        break;
    case 4:
        g_unk0x0054cbb2 = 0;
        g_unk0x0054d034 = 0;
        g_unk0x0054cb8e = 0;
        break;
    case 6:
        g_unk0x0054cbb6 = 1;
        StartAction(12, InitGameOver, UpdateGameOver, EndGameOver);
        break;
    case 8:
        g_unk0x0054cbb6 = 1;
        StartAction(11, InitArrest, UpdateArrest, EndArrest);
        break;
    }
}

// Shows the damage that the cars had after the last race.
// FUNCTION: SPEL 0x00439390
void ShowDamage()
{
    int object = g_playerObject;
    for (int i = 0; i < DAMAGE_REGION_COUNT; i++)
        if (g_playerDamageMeshes[i] != -1)
            g_objects[object].SetDamageMesh(i, g_playerDamageMeshes[i]);

    if (g_hasOpponents)
    {
        for (int i = 0; i < g_opponentCount; i++)
        {
            int object = g_racers[i].m_object;
            for (int j = 0; j < DAMAGE_REGION_COUNT; j++)
                if (g_racers[i].m_damageMeshes[j] != -1)
                    g_objects[object].SetDamageMesh(j, g_racers[i].m_damageMeshes[j]);
        }
    }
}

// FUNCTION: SPEL 0x00439440
void StartRace()
{
    SetGameState(1);
    ResetPlayer();
    g_unk0x0054cb8e = 1;
    g_isFinished = 0;
    g_unk0x0054cbb2 = 0;
    g_unk0x0054d034 = 0;
    ShowDamage();
}

// The keys that are not for driving. M, + and - (the camera), and D (the overlay) are only for testing.
// Ctrl, space and T gives 100 seconds, Ctrl, space and I makes the car invulnerable.
// FUNCTION: SPEL 0x00439470
void check_game_keys()
{
    if (g_tweakMode)
    {
        if (IsKeyDown('M'))
        {
            while (IsKeyDown('M'))
                ;
            if (++g_viewedOpponent > g_opponentCount)
                g_viewedOpponent = 0;
            if (g_viewedOpponent == g_opponentCount)
                SetCameraObject(g_playerObject);
            else
                SetCameraObject(g_aiRecords[g_viewedOpponent].m_object);
        }
        if (IsKeyDown(VK_ADD))
        {
            g_unk0x0054cc62 *= 1.1f;
            if (g_unk0x0054cc62 <= 0.0f)
                g_unk0x0054cc62 = 0.01f;
            g_d3dDevice.SetProjection(GetProjectionMatrix(0.5f / g_unk0x0054cc62, 12500.0f, PI * g_unk0x0054cc62));
        }
        if (IsKeyDown(VK_SUBTRACT))
        {
            g_unk0x0054cc62 *= 0.9090909f;
            if (g_unk0x0054cc62 <= 0.0f)
                g_unk0x0054cc62 = -0.01f;
            g_d3dDevice.SetProjection(GetProjectionMatrix(0.5f / g_unk0x0054cc62, 12500.0f, PI * g_unk0x0054cc62));
        }
    }
    if (IsKeyDown(VK_CONTROL) && IsKeyDown(VK_SPACE) && IsKeyDown('T') && !g_stages[g_stage].m_isCity)
    {
        g_message = 44;
        SetTimerLimit(11, 100000);
    }
    if (IsKeyDown(VK_CONTROL) && IsKeyDown(VK_SPACE) && IsKeyDown('I'))
    {
        g_message = 46;
        g_isInvulnerable = 1;
    }
    if (g_tweakMode && GetInputManager()->IsCommandIncreasing("CM_KEYB_D", "Keyboard0"))
    {
        if (++g_overlayDetail > 1)
            g_overlayDetail = 0;
        while (IsKeyDown('D'))
            ;
    }
    if (IsKeyDown(VK_ESCAPE) && g_gameState != 6 && g_gameState != 3)
    {
        g_overlay.m_state = OVERLAY_QUIT;
        g_unk0x0054cbca = 2;
    }
    if (IsKeyDown('P') && g_gameState != 6 && g_gameState != 3)
    {
        g_overlay.m_state = OVERLAY_PAUSE;
        g_unk0x0054cbca = 1;
    }
}

// The default material gets the texture as well.
inline void SelectTexture(int texture)
{
    g_materials[g_defaultMaterial]->SetTexture(texture);
    g_d3dDevice.SetTexture(texture);
}

// FUNCTION: SPEL 0x004398d0
void render_game()
{
    if (g_waitForVerticalBlank)
        g_directDraw2->WaitForVerticalBlank(DDWAITVB_BLOCKEND, 0);
    if (!g_unk0x0054cbc2)
        DrawSky();
    ClearViewport(0);
    if (!g_unk0x0054cbc2)
        SelectTexture(0);
    int error = GetDevice()->BeginScene();
    if (error)
        FatalError(" %s(%d) : D3DError Begin Scene : %s\n", SOURCE, 752, GetDirect3DError(error));
    g_road.Draw(GetFirstVisibleChunk(2), g_visibleChunks);
    DrawSkyMesh();
    if (!g_unk0x0054cbc2)
        SelectTexture(0);
    DrawObjects(GetFirstVisibleChunk(2), g_visibleChunks, g_unk0x0054cba6, 1);
    DrawParticleSystems(g_objectTypes[g_objects[g_playerObject].m_type].m_matrix);
    DrawWaypoints(GetFirstVisibleChunk(2), g_visibleChunks);
    if (g_radar && g_overlayDetail > 0 && g_gameState != 3)
        g_radarPicture.Draw();
    if (g_overlayDetail > 0)
        g_overlay.Render();
    DrawSkidMarks();
    DrawClouds();
    DrawFlag();
    error = GetDevice()->EndScene();
    if (error)
        FatalError(" %s(%d) : D3DError End Scene : %s\n", SOURCE, 797, GetDirect3DError(error));
    if (g_tweakMode && IsKeyDown(VK_F12))
    {
        PrintText(GetRenderfocus(), 10, 80, "frameRate: %f Real: %f", 1.0f / g_timing.GetElapsed(),
                  g_timing.m_elapsed <= 0.0f ? 0.0f : 1.0f / g_timing.m_elapsed);
        PrintText(GetRenderfocus(), 10, 100, "vchunks: %d", g_visibleChunks);
        PrintText(GetRenderfocus(), 10, 120, "road tris/verts: [%d]/[%d]", g_road.m_drawnTriangleCount,
                  g_road.m_drawnIndexCount);
        PrintText(GetRenderfocus(), 10, 140, "object tris/verts: [%d]/[%d]", GetTriangleCount(), GetIndexCount());
    }
}

// FUNCTION: SPEL 0x00439c20
void ShowFrame()
{
    switch (GetRenderfocus())
    {
    case SCREEN_BACK:
        ShowBackScreen();
        break;
    case SCREEN_BUFFER:
        StretchScreen(SCREEN_BUFFER, SCREEN_BACK, 0, 0, g_screenWidth, g_screenHeight, 0, 0, g_screenWidth,
                      g_screenHeight, 0);
        ShowBackScreen();
        break;
    default:
        FatalError("%s(%d) - (winmain) - Illegal renderfocus.\n", SOURCE, 853);
    }
}

// Where drawing starts: a part of the visible chunks lies behind the camera. Looking along the road
// that is the number that is asked for, looking back it is all but that number, and looking
// sideways half of them.
// FUNCTION: SPEL 0x00439c80
int GetFirstVisibleChunk(int behind)
{
    Vector3 direction = g_chunks[g_cameraChunk].m_direction;
    float length = Magnitude(direction);
    Vector3 road = direction / length;
    int camera = g_raceCameras.m_numbers[g_cameraKind];
    direction = g_cameras[camera].m_target - g_cameras[camera].m_position;
    length = Magnitude(direction);
    Vector3 view = direction / length;

    int chunk;
    float dot = DotProduct(road, view);
    if (dot > 0.0f)
    {
        if (dot > 0.5736f)
            chunk = g_cameraChunk - behind;
        else
            chunk = g_cameraChunk - g_visibleChunks / 2;
    }
    else
    {
        if (dot < -0.5736f)
            chunk = g_cameraChunk - g_visibleChunks + behind;
        else
            chunk = g_cameraChunk - g_visibleChunks / 2;
    }
    if (chunk < 0)
        chunk += g_chunkOrderCount - 1;
    return chunk;
}

// SYNTHETIC: SPEL 0x00439dc0
// $CRT_CPP_Initializer
