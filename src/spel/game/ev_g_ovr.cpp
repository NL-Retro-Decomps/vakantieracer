// The end of a race that the player lost. Original file: RED\Game\prog\ev_g_ovr.cpp. The ones
// before 0x004293a0 lie between ev_flits.cpp and it and the last one between it and ev_main.cpp,
// so for these the file is a guess. The names are ours.
//
// FatalError gets the path and the line of the original source, so they are written out here.
#include <windows.h>

#include <ddraw.h>
#include <stdlib.h>
#include <string.h>

#include "../dxdraw/ascii.h"
#include "../dxdraw/clipblit.h"
#include "../dxdraw/inifile.h"
#include "../dxdraw/initlib.h"
#include "../dxdraw/pformat.h"
#include "../dxdraw/surface.h"
#include "../engine/camera.h"
#include "../engine/math3d.h"
#include "../engine/object.h"
#include "../engine/timing.h"
#include "cm_main.h"
#include "cm_plr.h"
#include "events.h"
#include "gfx_main.h"
#include "gm_body.h"
#include "overlay.h"
#include "plr_car.h"
#include "plr_main.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\ev_g_ovr.cpp"

void MakeCloud(Vector3 position, Vector3 speed); // 0x00433620
void FillRectangle(int screen, int left, int top, int right, int bottom, int color); // 0x00492220

// A text that flies into the picture. Nothing calls the functions that make and draw it.
struct FlyingText
{
    int m_isInitted;
    int m_isVisible;
    int m_isLeaving;
    IDirectDrawSurface* m_surface;
    IDirectDrawSurface* m_screen;
    int m_width;
    int m_height;
    int m_y;
    int m_stepCount;
    int m_step;
    char m_text[20];
};

// 0 when the car is broken, 1 when the time is over and 2 after the third arrest.
// GLOBAL: SPEL 0x004f68d8
int g_gameOverCause = -1;

// GLOBAL: SPEL 0x004f68dc
int g_gameOverStart = -1;

// The camera goes round the car.
// GLOBAL: SPEL 0x0051a108
int g_orbitSteps = 0;

// GLOBAL: SPEL 0x0051a10c
float g_orbitDistance = 0.0f;

// GLOBAL: SPEL 0x0051a110
int g_unk0x0051a110 = 0;

// GLOBAL: SPEL 0x0051a114
int g_orbitAngle = 0;

// GLOBAL: SPEL 0x0051a118
int g_orbitAngleStep = 0;

// GLOBAL: SPEL 0x0051a11c
Vector3 g_orbitOffset;

// GLOBAL: SPEL 0x0051a1d4
int g_lastSmokeTime = 0;

inline Vector3 Rotate(const Vector3& vector, int angle)
{
    Vector3 result;
    result.x = Cosine(angle) * vector.x - Sine(angle) * vector.z;
    result.y = vector.y;
    result.z = Sine(angle) * vector.x + Cosine(angle) * vector.z;
    return result;
}

// FUNCTION: SPEL 0x00429100
void SmokeFromCar()
{
    int time = GetTickCount();
    if (time - g_lastSmokeTime < 200)
        return;
    g_lastSmokeTime = time;
    float z = rand() % 6 - 3 + 16.0f;
    int angle = (int)g_objectTypes[g_objects[g_playerObject].m_type].m_angle;
    int x = rand() % 18 - 9;
    Vector3 offset = Rotate(Vector3(x, 5.0f, z), angle);
    Vector3 speed = Rotate(Vector3(0.0f, 0.0f, 0.0f), angle);
    MakeCloud(g_playerMotion.m_position + offset, speed);
}

// Gives the camera of the game over the place of the current one.
// FUNCTION: SPEL 0x00429260
void PlaceGameOverCamera()
{
    int from = g_cameraKind;
    int to = g_raceCameras.m_numbers[ARREST_CAMERA];
    Vector3 position, target;

    if (g_cameras[from].m_position_lock)
        position = g_cameras[from].GetPositionLockOffset();
    else
    {
        position.x = 0.0f;
        position.y = 0.0f;
        position.z = 0.0f;
    }
    if (g_cameras[from].m_target_lock)
        target = g_cameras[from].GetTargetLockOffset();
    else
    {
        target.x = 0.0f;
        target.y = 0.0f;
        target.z = 0.0f;
    }
    int type = g_objects[g_playerObject].m_type;
    g_cameras[to].LockPosition(type, position);
    g_cameras[to].LockTarget(type, target);
    g_cameras[to].Update();
    SetCameraKind(ARREST_CAMERA);
}

// FUNCTION: SPEL 0x004293a0
void ShowFlyingText(FlyingText* text)
{
    if (!text->m_isInitted)
        FatalError("%s (%d) Text structure not initted yet!", SOURCE, 181);
    text->m_isVisible = 1;
}

// Draws the text on a screen that is not in use and copies it from there.
// FUNCTION: SPEL 0x004293d0
void MakeFlyingText(FlyingText* text, const char* string, Font* font, int y, float seconds, int isVisible)
{
    SetFont(font);
    text->m_width = GetTextWidth(string);
    text->m_height = g_font->m_glyphs['A'].m_image->m_height;
    text->m_y = y;
    text->m_screen = GetScreenSurface(GetRenderfocus());
    text->m_surface = CreateSurface(text->m_width, text->m_height);
    RestoreSurface(text->m_surface);
    DDCOLORKEY key;
    key.dwColorSpaceHighValue = key.dwColorSpaceLowValue = ConvertColor(255, 8);
    int error = text->m_surface->SetColorKey(DDCKEY_SRCBLT, &key);
    if (error)
        FatalError("Error setting color key %s!", GetDirectDrawError(error));
    ClearSurface(text->m_surface, ConvertColor(255, 8));
    error = g_bufferScreen->SetColorKey(DDCKEY_SRCBLT, &key);
    if (error)
        FatalError("Error setting color key %s!", GetDirectDrawError(error));
    int screen;
    switch (GetRenderfocus())
    {
    case SCREEN_FRONT:
        screen = SCREEN_BACK;
        break;
    case SCREEN_BACK:
        screen = SCREEN_BUFFER;
        break;
    case SCREEN_BUFFER:
        screen = SCREEN_BACK;
        break;
    default:
        FatalError("%s (%d) Unknown renderfocus. Focus: %d", SOURCE, 257, GetRenderfocus());
        break;
    }
    FillRectangle(screen, 0, 0, text->m_width, text->m_height, ConvertColor(255, 8));
    PrintInFont(screen, 0, 0, string);
    IDirectDrawSurface* surface = GetScreenSurface(screen);
    CopySurface(surface, text->m_surface, 0, 0, text->m_width, text->m_height, 0, 0, text->m_width, text->m_height, 8);
    text->m_stepCount = (int)(seconds / g_timing.GetElapsed());
    text->m_step = 0;
    if (strlen(string) >= sizeof(text->m_text))
        FatalError("%s (%d) String too long for gfx\n Length: %d", SOURCE, 283, strlen(string));
    strcpy(text->m_text, string);
    text->m_isVisible = isVisible;
    text->m_isLeaving = 0;
    text->m_isInitted = 1;
}

// The text comes from the sides: the even lines from the right, the odd ones from the left. It
// leaves the same way. Returns 1 when it is there, or gone.
// FUNCTION: SPEL 0x004295e0
int DrawFlyingText(FlyingText* text)
{
    if (!text->m_isInitted)
        FatalError("%s (%d) Text structure not initted yet!", SOURCE, 317);
    if (!text->m_isVisible)
        return 0;
    int x = (g_screenWidth - text->m_width) / 2;
    int y = text->m_y;
    if (text->m_step == text->m_stepCount - 1 && !text->m_isLeaving)
    {
        CopySurface(text->m_surface, text->m_screen, 0, 0, text->m_width, text->m_height, x, y, x + text->m_width,
                    y + text->m_height, 8);
        return 1;
    }
    int angle = 1024 / text->m_stepCount * text->m_step;
    for (int row = 0; row < text->m_height; row++)
    {
        int left;
        if (row & 1)
        {
            int from = -text->m_width;
            left = from + (int)(Sine(angle) * (x - from));
        }
        else
        {
            int from = g_screenWidth;
            left = from - (int)(Sine(angle) * (from - x));
        }
        if (left + text->m_width > 0 && left < g_screenWidth)
        {
            int start = 0;
            int count = text->m_width;
            if (left < 0)
            {
                start = -left;
                count = left + text->m_width;
                left = 0;
            }
            else if (left + text->m_width > g_screenWidth)
                count = g_screenWidth - left;
            CopySurface(text->m_surface, text->m_screen, start, row, start + count, row + 1, left, y + row,
                        left + count, y + row + 1, 8);
        }
    }
    if (!text->m_isLeaving)
    {
        text->m_step++;
        if (text->m_step >= text->m_stepCount)
        {
            text->m_step = text->m_stepCount - 1;
            return 1;
        }
    }
    else
    {
        text->m_step--;
        if (text->m_step < 0)
        {
            text->m_step = 0;
            return 1;
        }
    }
    return 0;
}

// FUNCTION: SPEL 0x004297c0
void DeleteFlyingText(FlyingText* text)
{
    if (!text->m_isInitted)
        FatalError("%s (%d) Text not initted yet!", SOURCE, 442);
    text->m_surface->Release();
    text->m_isVisible = 0;
    text->m_isInitted = 0;
}

// FUNCTION: SPEL 0x00429800
void InitGameOver()
{
    SetView(1);
    PlaceGameOverCamera();
    switch (g_gameOverCause)
    {
    case -1:
        FatalError("%s (%d) No game over mode set!", SOURCE, 480);
        break;
    case 0:
        g_overlay.m_state = OVERLAY_TOTAL_LOSS;
        break;
    case 1:
        break;
    case 2:
        g_overlay.m_state = OVERLAY_ARRESTED;
        break;
    default:
        FatalError("%s (%d) Illegal game over mode set: %d!", SOURCE, 498, g_gameOverCause);
        break;
    }

    g_orbitSteps = (int)(8.0f / g_timing.GetElapsed());
    g_unk0x0051a110 = 0;
    Vector3 offset = g_cameras[g_raceCameras.m_numbers[g_cameraKind]].GetPositionLockOffset();
    g_orbitOffset = offset;
    g_orbitAngle = -1024;
    g_orbitDistance = (float)sqrt(offset.x * offset.x + offset.z * offset.z);
    g_orbitAngleStep = (int)(4096.0f / g_orbitSteps);
}

// Waits a second and then for Escape, Enter or the space bar.
// FUNCTION: SPEL 0x00429930
int UpdateGameOver()
{
    if (g_unk0x0054cff8 >= 99)
        SmokeFromCar();
    float x = Cosine(g_orbitAngle) * g_orbitDistance;
    float z = Sine(g_orbitAngle) * g_orbitDistance;
    Vector3 offset;
    offset.x = x;
    offset.z = z;
    offset.y = g_orbitOffset.y;
    g_cameras[g_raceCameras.m_numbers[ARREST_CAMERA]].SetPositionLockOffset(offset);
    g_orbitAngle += g_orbitAngleStep;
    if (g_gameOverStart == -1)
        g_gameOverStart = GetTickCount();
    if (GetTickCount() - g_gameOverStart < 1000)
        return 0;
    if (!IsKeyDown(VK_ESCAPE) && !IsKeyDown(VK_RETURN) && !IsKeyDown(VK_SPACE))
        return 0;
    return 1;
}

// FUNCTION: SPEL 0x00429a30
void EndGameOver()
{
    SetGameState(4);
}

// SYNTHETIC: SPEL 0x00429a40
// $CRT_CPP_Initializer
