// The sky, a wide picture behind the road that moves along when the camera turns. Original file:
// RED\Game\prog\gfx_sky.cpp; that is a guess for the last two functions. init_moving_sky is named by
// its message, the other names are ours.
//
// FatalError gets the path and the line of the original source, so they are written out here.
#include <string> // the original has its start-up function here (0x004323a0)

#include "../dxdraw/initlib.h"
#include "../dxdraw/rcpcx.h"
#include "../dxdraw/surface.h"
#include "gm_body.h"
#include "settings.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\gfx_sky.cpp"

// GLOBAL: SPEL 0x0053ea28
IDirectDrawSurface* g_sky = 0;

// The place in the picture that is at the left of the screen.
// GLOBAL: SPEL 0x0053ea2c
int g_skyX = 0;

// GLOBAL: SPEL 0x0053ea30
int g_skyY = 0;

// g_skyX after it last went over an edge of the picture. Nothing reads it.
// GLOBAL: SPEL 0x0053ea34
float g_wrappedSkyX = 0.0f;

// GLOBAL: SPEL 0x0053ea38
int g_skyWidth = 0;

// GLOBAL: SPEL 0x0053ea3c
int g_skyHeight = 0;

// The size of the sky on the screen.
// GLOBAL: SPEL 0x0053ea40
int g_skyViewWidth = 0;

// GLOBAL: SPEL 0x0053ea44
int g_skyViewHeight = 0;

// At the right edge of the picture the sky is drawn in two parts.
// GLOBAL: SPEL 0x0053ea48
int g_hasSecondSkyPart = 0;

// GLOBAL: SPEL 0x0053ea4c
RECT g_skySource = {0};

// GLOBAL: SPEL 0x0053ea5c
RECT g_skyDestination = {0};

// GLOBAL: SPEL 0x0053ea6c
RECT g_secondSkySource = {0};

// GLOBAL: SPEL 0x0053ea7c
RECT g_secondSkyDestination = {0};

// GLOBAL: SPEL 0x0053ea8c
int g_isSkyLoaded = 0;

void SetSkyParts();

// FUNCTION: SPEL 0x00432000
void init_moving_sky()
{
    g_sky = 0;
    if (!g_isHighColor && !g_background)
    {
        switch (g_resolution)
        {
        case 0:
            g_sky = LoadPicture(g_stages[g_stage].m_lowSky, &g_skyWidth, &g_skyHeight);
            break;
        case 1:
            g_sky = LoadPicture(g_stages[g_stage].m_highSky, &g_skyWidth, &g_skyHeight);
            break;
        case 2:
            g_sky = LoadPicture(g_stages[g_stage].m_highSky, &g_skyWidth, &g_skyHeight);
            break;
        case 3:
            g_sky = LoadPicture(g_stages[g_stage].m_highSky, &g_skyWidth, &g_skyHeight);
            break;
        default:
            FatalError("(init_moving_sky) %s(%d) : Invalid screen size", SOURCE, 56);
            return;
        }

        g_skyViewWidth = g_screenWidth;
        g_skyViewHeight = g_screenHeight - g_screenHeight / 3;
        g_wrappedSkyX = 0.0f;
        g_skyX = 0;
        g_skyY = 0;
        SetSkyParts();
        g_isSkyLoaded = 1;
    }
}

// FUNCTION: SPEL 0x00432120
void CloseSky()
{
    if (g_isSkyLoaded)
    {
        g_sky->Release();
        g_sky = 0;
    }
}

// FUNCTION: SPEL 0x00432140
void DrawSkyPart(RECT* destination, RECT* source)
{
    int error;
    switch (GetRenderfocus())
    {
    case 1:
        RestoreSurface(g_backSurface);
        error = g_backSurface->Blt(destination, g_sky, source, DDBLT_WAIT, 0);
        if (error)
            FatalError(" %s(%d) : blitting error (%s).", SOURCE, 96, GetDirectDrawError(error));
        break;
    case 2:
        RestoreSurface(g_bufferScreen);
        error = g_bufferScreen->Blt(destination, g_sky, source, DDBLT_WAIT, 0);
        if (error)
            FatalError(" %s(%d) : blitting error (%s).", SOURCE, 105, GetDirectDrawError(error));
        break;
    }
}

// FUNCTION: SPEL 0x00432200
void DrawSky()
{
    if (g_isSkyLoaded)
    {
        DrawSkyPart(&g_skyDestination, &g_skySource);
        if (g_hasSecondSkyPart)
            DrawSkyPart(&g_secondSkyDestination, &g_secondSkySource);
    }
}

// FUNCTION: SPEL 0x00432240
void SetSkyParts()
{
    if (g_skyX <= g_skyWidth - g_skyViewWidth)
    {
        g_skyDestination.left = 0;
        g_skyDestination.right = g_skyViewWidth;
        g_skyDestination.top = 0;
        g_skyDestination.bottom = g_skyViewHeight;
        g_skySource.left = g_skyX;
        g_skySource.right = g_skyX + g_skyViewWidth;
        g_skySource.top = g_skyY;
        g_skySource.bottom = g_skyY + g_skyViewHeight;
        g_hasSecondSkyPart = 0;
    }
    else
    {
        int width = g_skyWidth - g_skyX;
        g_skyDestination.left = 0;
        g_skyDestination.right = width;
        g_skyDestination.top = 0;
        g_skyDestination.bottom = g_skyViewHeight;
        g_skySource.left = g_skyX;
        g_skySource.right = g_skyX + width;
        g_skySource.top = g_skyY;
        g_skySource.bottom = g_skyY + g_skyViewHeight;
        g_secondSkyDestination.left = width;
        g_secondSkyDestination.right = g_skyViewWidth;
        g_secondSkyDestination.top = 0;
        g_secondSkyDestination.bottom = g_skyViewHeight;
        g_secondSkySource.left = 0;
        g_secondSkySource.right = g_skyViewWidth - width;
        g_secondSkySource.top = g_skyY;
        g_secondSkySource.bottom = g_skyY + g_skyViewHeight;
        g_hasSecondSkyPart = 1;
    }
}

// FUNCTION: SPEL 0x00432330
void MoveSky(float turn)
{
    g_skyX = (int)((turn + 1.0f) * -(g_skyWidth / 2));
    if (g_skyX < 0)
    {
        g_skyX += g_skyWidth;
        g_wrappedSkyX = g_skyX;
    }
    if (g_skyX >= g_skyWidth)
    {
        g_skyX -= g_skyWidth;
        g_wrappedSkyX = g_skyX;
    }
    SetSkyParts();
}

// SYNTHETIC: SPEL 0x004323a0
// $CRT_CPP_Initializer
