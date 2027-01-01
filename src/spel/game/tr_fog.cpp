// The fog, triggers 16 and 17. The file has no known name, so this one is ours, like the other names.
#include <string> // the original has its start-up function here (0x00441060)

#include "../engine/viewport.h"
#include "events.h"
#include "plr_car.h"
#include "settings.h"
#include "triggers.h"

// Nothing sets it to 1, so the color of the fog never changes.
// GLOBAL: SPEL 0x0054e2e8
int g_isFogChanging = 0;

// The color changes once in so many frames.
// GLOBAL: SPEL 0x0054e2f0
int g_fogInterval = 0;

// GLOBAL: SPEL 0x0054e2f4
int g_fogFrame = 0;

// GLOBAL: SPEL 0x0054e2f8
int g_fogRed = 0;

// GLOBAL: SPEL 0x0054e2fc
int g_fogGreen = 0;

// GLOBAL: SPEL 0x0054e300
int g_fogBlue = 0;

// Likely the start and the end of the fog: TriggerFogEnd gives SetFogStart the same 3.5. Nothing reads the two.
// GLOBAL: SPEL 0x0054e304
float g_fogStart = 0;

// GLOBAL: SPEL 0x0054e308
float g_fogEnd = 0;

// FUNCTION: SPEL 0x00440770
void StartFogChange()
{
    StartAction(5, InitFogChange, UpdateFogChange, EndFogChange);
}

// Trigger 16.
// FUNCTION: SPEL 0x00440790
void TriggerFog(int object)
{
    if (g_playerObject == object)
    {
        g_fogRed = 0;
        g_fogGreen = 0;
        g_fogBlue = 255;
        g_fogStart = 3.5f;
        g_fogEnd = 2000.0f;
        g_fogInterval = 1;
        g_fogFrame = 0;
    }
}

// Trigger 17.
// FUNCTION: SPEL 0x004407e0
void TriggerFogEnd(int object)
{
    if (g_playerObject == object)
    {
        g_d3dDevice.EnableFog(0);
        g_d3dDevice.SetFogColor(0xc8c8ff);
        g_d3dDevice.SetFogStart(3.5f);
        g_d3dDevice.SetFogEnd(1000.0f);
        g_isFogChanging = 0;
    }
}

// FUNCTION: SPEL 0x00440a90
void StartFog()
{
    if (g_isHighColor)
    {
        g_d3dDevice.EnableFog(1);
        g_d3dDevice.SetFogColor(0xb4b4c8);
        g_d3dDevice.SetFogStart(3.5f);
        g_d3dDevice.SetFogEnd(1000.0f);
    }
}

// Nothing calls it.
// FUNCTION: SPEL 0x00440dc0
void StopFog()
{
    if (g_isHighColor)
    {
        g_d3dDevice.EnableFog(0);
        g_d3dDevice.SetFogColor(0xb4b4c8);
        g_d3dDevice.SetFogStart(3.5f);
        g_d3dDevice.SetFogEnd(1000.0f);
    }
}

// SYNTHETIC: SPEL 0x00441060
// $CRT_CPP_Initializer
