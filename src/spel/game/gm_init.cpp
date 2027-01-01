// Setting up the race. Original file: RED\Game\prog\gm_init.cpp. The names are ours, except
// set_game_render_states and set_game_display, which are in messages.
//
// FatalError gets the path and the line of the original source, so they are written out here.
#include <iostream>

// GLOBAL: SPEL 0x0054b90d
// _Ios_init

// GLOBAL: SPEL 0x0054b90c
// _Wios_init

#include <string.h>
#include <windows.h>

#include "../davisupportlib/format.h"
#include "../dxdraw/clipblit.h"
#include "../dxdraw/inifile.h"
#include "../dxdraw/initlib.h"
#include "../dxdraw/surface.h"
#include "../engine/animsys.h"
#include "../engine/d3dev.h"
#include "../engine/d3dutils.h"
#include "../engine/ifc_main.h"
#include "../engine/math3d.h"
#include "../engine/obj_dmg.h"
#include "../engine/obj_mstx.h"
#include "../engine/object3d.h"
#include "../engine/texture.h"
#include "ai_main.h"
#include "ai_traf.h"
#include "anm_type.h"
#include "car_snd.h"
#include "events.h"
#include "gfx_dome.h"
#include "gfx_flag.h"
#include "gfx_main.h"
#include "gfx_radr.h"
#include "gm_body.h"
#include "gm_clock.h"
#include "gm_config.h"
#include "overlay.h"
#include "plr_car.h"
#include "raceconsole.h"
#include "settings.h"
#include "snd_main.h"
#include "triggers.h"
#include "vehicles.h"

// It belongs to anm_type.cpp. The build links the files by name, and there it would come right
// behind the globals of ai_wmap.cpp, where the program has those of car_cops.cpp: the loops over
// g_wayRecords compare with the address behind that array.
// GLOBAL: SPEL 0x00563538
AnimTypes g_animTypes;

extern EngineSound g_unk0x0054cf48;

int FindStart();                                                                            // 0x004414a0
void CheckAnimationFiles();                                                                 // 0x00450110
void ClearCarList();                                                                        // 0x00419ce0
void FindArrestSamples();                                                                   // 0x004288a0
void InitActions();                                                                         // 0x00429c00
void InitGameCars();                                                                        // 0x004198c0
void InitObjectHandlers();                                                                  // 0x0043ef80
void InitPaths();                                                                           // 0x0044d0a0
void InitRaceEmitter();                                                                     // 0x0044b520
void InitShadows();                                                                         // 0x00431340
void InitSkidMarks();                                                                       // 0x00431b10
void InitSound();                                                                           // 0x0043c7a0
void LoadFonts();                                                                           // 0x0042a5e0
void LoadSettings();                                                                        // 0x00435af0
void MakeShadow();                                                                          // 0x00419bd0
void SetAddedColor(float red, float green, float blue);                                     // 0x004773f0
void SetCollisionDetection(int isOn);                                                       // 0x00476b10
void ShowNextStep();                                                                        // 0x0042e2c0
void init_all_triggers();                                                                   // 0x004411f0
void init_clouds();                                                                         // 0x00433900
void init_game_cameras();                                                                   // 0x00426000
void init_moving_sky();                                                                     // 0x00432000
void init_sparks();                                                                         // 0x00432b80
void InitAnimations();                                                                      // 0x004505d0
void LoadAnimations();                                                                      // 0x004508f0
void SetTextureSource(int source);                                                          // 0x004870c0
void SetTextureSquare(int isSquare);                                                        // 0x00487100
void SetMainTextureParts(float parts);                                                      // 0x00487120
void LoadMainTexture(const char* name);                                                     // 0x00487190
void AllocateMeshes(int count);                                                             // 0x004890a0
void SetTransparentColor(int color);                                                        // 0x00491500
void SetDarkColors(int isDark);                                                             // 0x00496c50

const int BLEND_COUNT = 13;

// Its size is 34 bytes, so it is packed.
#pragma pack(push, 1)
struct Blend
{
    unsigned int m_flag;
    char m_name[30];
};
#pragma pack(pop)

// FUNCTION: SPEL 0x00437ac0
void LogBlends()
{
    Blend blends[BLEND_COUNT] = {
        {D3DPBLENDCAPS_BOTHINVSRCALPHA, "BOTHINVSRCALPHA"},
        {D3DPBLENDCAPS_BOTHSRCALPHA, "BOTHSRCALPHA"},
        {D3DPBLENDCAPS_DESTALPHA, "DESTALPHA"},
        {D3DPBLENDCAPS_DESTCOLOR, "DESTCOLOR"},
        {D3DPBLENDCAPS_INVDESTALPHA, "INVDESTALPHA"},
        {D3DPBLENDCAPS_INVDESTCOLOR, "INVDESTCOLOR"},
        {D3DPBLENDCAPS_INVSRCALPHA, "INVSRCALPHA"},
        {D3DPBLENDCAPS_INVSRCCOLOR, "INVSRCCOLOR"},
        {D3DPBLENDCAPS_ONE, "ONE"},
        {D3DPBLENDCAPS_SRCALPHA, "SRCALPHA"},
        {D3DPBLENDCAPS_SRCALPHASAT, "SRCALPHASAT"},
        {D3DPBLENDCAPS_SRCCOLOR, "SRCCOLOR"},
        {D3DPBLENDCAPS_ZERO, "ZERO"},
    };

    if (GetDebug())
    {
        for (int i = 0; i < BLEND_COUNT; i++)
        {
            if (blends[i].m_flag & g_sourceBlends)
                Log("%s source blend mode supported.\n", blends[i].m_name);
            else
                Log("%s source blend mode not supported.\n", blends[i].m_name);
            if (blends[i].m_flag & g_destinationBlends)
                Log("%s destination blend mode supported.\n", blends[i].m_name);
            else
                Log("%s destination blend mode not supported.\n", blends[i].m_name);
        }
    }
}

// FUNCTION: SPEL 0x00437f20
int FindBlends()
{
    if (!g_unk0x0054cbc2)
        return 0;

    Log("Checking alpha blending capabalities...\n");
    D3DDEVICEDESC hardware;
    D3DDEVICEDESC emulation;
    memset(&hardware, 0, sizeof(hardware));
    hardware.dwSize = sizeof(hardware);
    memset(&emulation, 0, sizeof(emulation));
    emulation.dwSize = sizeof(emulation);
    if (GetDevice()->GetCaps(&hardware, &emulation))
    {
        Log("Can't get alpha caps: alpha blending disabled.\n");
        return 0;
    }
    if (!hardware.dpcTriCaps.dwSrcBlendCaps && !hardware.dpcTriCaps.dwDestBlendCaps)
    {
        Log("No source or destination alpha blending supported.\n");
        return 0;
    }
    g_sourceBlends = hardware.dpcTriCaps.dwSrcBlendCaps;
    g_destinationBlends = hardware.dpcTriCaps.dwDestBlendCaps;
    Log("Alpha blending supported.\n");
    return 1;
}

// FUNCTION: SPEL 0x00437ff0
void CheckAlphaBlending()
{
    if (g_unk0x0054cbc2 && FindBlends())
        LogBlends();
    else
        g_alphaBlending = 0;
}

// FUNCTION: SPEL 0x00438020
void InitGraphics()
{
    SetRotationOrder(0);
    AllocateMeshes(1000);
    CreateDamages(1000);
    Log("Initing textures %d\n", 100);
    if (!g_unk0x0054cbc2)
    {
        SetMainTextureParts(6.0f);
        g_animSystem.SetUseMainTexture(1);
    }
    InitTextures(100);
    Log("loading background pic\n");
    if (!g_unk0x0054cbc2)
        LoadMainTexture("init.pcx");
    if (g_unk0x0054cbc2)
    {
        if (g_gamma)
            SetDarkColors(0);
        if (g_gamma)
            SetDarkColors(1);
        SetTextureSource(1);
        SetTransparentColor(0x7f00ff);
    }
    LoadPalettes();
    if (g_resizeTextures)
        SetTextureSquare(1);
    Log("Initing objects %d\n", 2500);
    AllocateObjectTypes(2500);
    CheckAlphaBlending();
}

// FUNCTION: SPEL 0x00438120
void LoadAnimationTypes()
{
    Log("load_anim_config\n");
    InitAnimations();
    LoadAnimations();
}

// FUNCTION: SPEL 0x00438140
void set_game_render_states()
{
    Log("set_game_render_states\n");
    if (g_unk0x0054cbc2)
        g_d3dDevice.SetTextureBlend(D3DTBLEND_MODULATE);
    else
        g_d3dDevice.SetTextureBlend(D3DTBLEND_COPY);

    set_ini_filename(g_configFiles.Find("Game Settings")->c_str());
    if (read_ini_value_setting("OPTIONS", "FILTER") == 2)
    {
        if (g_unk0x0054cbc2)
            g_d3dDevice.SetTextureFilter(2);
    }
    else
    {
        g_d3dDevice.SetTextureFilter(0);
    }
    if (g_unk0x0054cbc2)
        g_d3dDevice.SetShadeMode(D3DSHADE_GOURAUD);
}

// FUNCTION: SPEL 0x00438330
void set_game_display()
{
    switch (GetResolution())
    {
    case 0:
        g_resolution = 0;
        g_unk0x0054cbc2 = 0;
        g_isPaletteMode = 1;
        break;
    case 1:
        g_resolution = 1;
        g_unk0x0054cbc2 = 0;
        g_isPaletteMode = 1;
        break;
    case 2:
    case 3:
        g_resolution = 1;
        g_unk0x0054cbc2 = 1;
        g_isPaletteMode = 0;
        break;
    case 4:
        g_resolution = 2;
        g_unk0x0054cbc2 = 1;
        g_isPaletteMode = 0;
        break;
    case 7:
        g_resolution = 3;
        g_unk0x0054cbc2 = 1;
        g_isPaletteMode = 0;
        break;
    case 8:
        g_resolution = 4;
        g_unk0x0054cbc2 = 1;
        g_isPaletteMode = 0;
        break;
    case 9:
        g_resolution = 5;
        g_unk0x0054cbc2 = 1;
        g_isPaletteMode = 0;
        break;
    case 5:
    case 6:
        g_resolution = 0;
        g_unk0x0054cbc2 = 1;
        g_isPaletteMode = 0;
        break;
    default:
        FatalError("(set_game_display) %s(%d) : Invalid resolution GAME supports only 320x200 OR 640x480",
                   "D:\\Work\\RED\\Game\\prog\\gm_init.cpp", 462);
    }
    SetRoadHasOwnTextures(g_unk0x0054cbc2);
}

// How long a distance may take at a speed, in milliseconds. Easier races give more time.
// FUNCTION: SPEL 0x004384d0
int GetTimeForDistance(float speed, int distance)
{
    int length = distance * 10.0f;
    if (!g_unk0x0054cbc6)
        return (int)(length / (speed * 0.4f)) * 1000;
    return (int)(length / (speed * 0.65f)) * 1000;
}

// FUNCTION: SPEL 0x00438530
void InitTimers()
{
    CreateTimer(0, g_stages[g_stage].m_timer * 1000, 0);

    set_ini_filename(g_configFiles.Find("Game Settings")->c_str());
    g_checkpointSpeed = read_ini_value_setting("PLAYER", "checkpoint_speed");
    if (g_checkpointSpeed <= 0)
        g_checkpointSpeed = 50;
    g_timeLeft = read_ini_value_setting("PLAYER", "checkpoint_value") * g_checkpointSpeed;
    if (g_timeLeft <= 0)
        g_timeLeft = 5000;
    CreateTimer(11, g_timeLeft, 1);
}

// Finds out whether a texture can be copied to a surface of another size. Nothing calls it. A bug of
// the original: with g_resolution above 1 the texture has no value.
// FUNCTION: SPEL 0x004385e0
void CheckTextureCopy()
{
    int texture;
    switch (g_resolution)
    {
    case 0:
        texture = g_animSystem.FindTexture("LORADAR.PCX");
        break;
    case 1:
        texture = g_animSystem.FindTexture("HIRADAR.PCX");
        break;
    }
    IDirectDrawSurface* surface = CreateSurface(16, 16);
    IDirectDrawSurface* source = g_textures[texture].m_memorySurface;
    if (!StretchSurface(surface, source))
        g_textureCopy = 0;
    surface->Release();
}

// FUNCTION: SPEL 0x00438650
void InitColorKey()
{
    DDCOLORKEY key;
    key.dwColorSpaceLowValue = 0;
    key.dwColorSpaceHighValue = 0;
    int error = g_bufferScreen->SetColorKey(DDCKEY_SRCBLT, &key);
    if (error)
        FatalError("Error setting color key %s!", GetDirectDrawError(error));
}

// FUNCTION: SPEL 0x004386a0
void ResetLap()
{
    g_lap = 0;
}

// Makes the variable Invulnerable of the console.
// FUNCTION: SPEL 0x004386b0
void InitConsole()
{
    RaceConsole::Create();
    RaceConsole::Get()->Init();
    RInt variable("Invulnerable", &g_isInvulnerable);
    RaceConsole::Get()->m_variables.Add(&variable, "RInt");
}

// Everything that a race needs before it can start. Some messages name a function that is not called,
// such as check_texture_copy.
// FUNCTION: SPEL 0x00438820
void InitGame()
{
    Log("==== Entry init_game ====\n");
    InitConsole();
    Log("set_game_display ( )\n");
    set_game_display();
    Log("ini_load_all ( )\n");
    LoadSettings();
    Log("init_3d_library ( )\n");
    InitGraphics();
    if (g_unk0x0054cbc6)
    {
        g_maxTrafficRight = 10;
        g_maxTrafficLeft = 14;
    }
    else
    {
        g_maxTrafficRight = 5;
        g_maxTrafficLeft = 7;
    }
    Log("set_game_render_states ( )\n");
    set_game_render_states();
    g_d3dDevice.SetProjection(GetProjectionMatrix(1.5f, 12500.0f, PI * 0.45f));
    Log("init_game_info()\n");
    ResetLap();
    CheckAnimationFiles();
    Log("init_2d_graphics ( )\n");
    LoadAnims();
    Log("init_color_key_bufferscreen()\n");
    InitColorKey();
    Log("init_ascii_fonts()\n");
    LoadFonts();
    Log("init_moving_sky( )\n");
    init_moving_sky();
    Log("init_game_actions()\n");
    InitActions();
    Log("InitSndFxEngine()\n");
    InitSound();
    int type = g_vehicles.Get(FormatString("RACER_%d", g_playerCar)).m_type;
    g_configFiles.Register("CAR_SND.INI", "Car Sound Settings");
    g_unk0x0054cf48.Load(type, "Car Sound Settings");
    FindArrestSamples();
    Log("init_3d_anim_config ( )\n");
    LoadAnimationTypes();
    g_overlay.Init(OVERLAY_WAIT_SCREEN);
    g_overlay.AddWaitScreen();
    ShowNextStep();
    g_configFiles.Register("ANMTYPES.INI", "Animation Definitions");
    g_animTypes.Load("Animation Definitions");
    Log("check_texture_copy ( )\n");
    Log("rceng_init_engine ( )\n");
    int texture1 = LoadTextureOnce(g_stages[g_stage].m_textures[0], g_unk0x0054cbc2, 1);
    int texture2 = LoadTextureOnce(g_stages[g_stage].m_textures[1], g_unk0x0054cbc2, 1);
    int texture3 = LoadTextureOnce(g_stages[g_stage].m_textures[3], g_unk0x0054cbc2, 1);
    int texture4 = LoadTextureOnce(g_stages[g_stage].m_textures[2], g_unk0x0054cbc2, 1);
    SetEngine(2500, texture1, texture2, texture3, texture4);
    ShowNextStep();
    Log("init_track_object_types()\n");
    InitObjectHandlers();
    Log("init_all_triggers()\n");
    init_all_triggers();
    Log("clear_car_list ( )\n");
    ClearCarList();
    Log("init_car_shadow_object ( )\n");
    MakeShadow();
    InitShadows();
    Log("init_ai_states(  )\n");
    InitAiStates(50);
    Log("init_cop_ai_states( )\n");
    Log("rceng_load_etappe ( )\n");
    LoadStage(g_stages[g_stage].m_mapName);
    if (!g_startChunk)
        g_startChunk = FindStart();
    if (!g_collisionsOff)
        SetCollisionDetection(1);
    else
        SetCollisionDetection(0);
    Log("init_particle_emitters()\n");
    InitRaceEmitter();
    if (g_radar)
    {
        Log("init_radar()\n");
        g_radarPicture.Create(g_unk0x0054cbc2, g_hasOpponents);
    }
    Log("init_sparks()\n");
    init_sparks();
    Log("init_clouds()\n");
    init_clouds();
    Log("init_finish_flag()\n");
    InitFlag();
    Log("init_skidmarks()\n");
    InitSkidMarks();
    ShowNextStep();
    Log("init_bkg ()\n");
    InitSkyMesh();
    Log("init_game_cars ( )\n");
    InitGameCars();
    Log("init_3d_paths()\n");
    InitPaths();
    Log("init_etappe_timer()\n");
    InitTimers();
    ShowNextStep();
    Log("init_game_cameras ( )\n");
    init_game_cameras();
    SetAddedColor(g_stages[g_stage].m_ambientRed, g_stages[g_stage].m_ambientGreen,
                  g_stages[g_stage].m_ambientBlue);
    g_overlay.AddRaceElements();
    g_overlay.m_state = OVERLAY_RACE;
    SetSoundVolume();
}

// SYNTHETIC: SPEL 0x00438d40
// $CRT_CPP_Initializer
