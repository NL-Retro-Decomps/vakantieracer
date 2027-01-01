// The flash of a speed camera, and the change of the fog. Original file: RED\Game\prog\ev_flits.cpp.
// The names are ours.
#include "../dxdraw/clipblit.h"
#include "../dxdraw/initlib.h"
#include "../dxdraw/pal.h"
#include "../dxdraw/pformat.h"
#include "../dxdraw/surface.h"
#include "../engine/d3dev.h"
#include "../engine/object.h"
#include "events.h"
#include "gm_body.h"
#include "plr_car.h"
#include "settings.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\ev_flits.cpp"

// GLOBAL: SPEL 0x00519d04
PALETTEENTRY g_flashPalette[256];

// GLOBAL: SPEL 0x0051a104
int g_flashFrame;

void ClearScreen(int screen, int color); // 0x00492390

// Goes from one shade to another. The check never does anything: a byte is not above 255.
// FUNCTION: SPEL 0x00428b40
unsigned char MixShades(unsigned char from, unsigned char to, int percentage)
{
    unsigned char shade = from + (to - from) * percentage / 100;
    if (shade > 255)
        shade = 255;
    return shade;
}

// Only in high color, and not for the buffer itself. Nothing calls this one and the next.
// FUNCTION: SPEL 0x00428b80
void FillScreen(int screen, int color)
{
    if (!g_isPaletteMode && screen != SCREEN_BUFFER)
    {
        CopyScreen(screen, SCREEN_BUFFER, 0, 0, g_screenWidth - 1, g_screenHeight - 1, 0);
        int pixel = ConvertColor(color, 8);
        pixel |= pixel << 16;
        int pitch;
        int* pixels = (int*)LockSurface(g_bufferScreen, &pitch);
        pitch >>= 2;
        int start = 0;
        for (int y = 0; y < g_screenHeight; y++)
        {
            for (int x = 0; x < g_screenWidth / 2; x++)
                pixels[start + x] = pixel;
            start += pitch;
        }
        UnlockSurface(g_bufferScreen, pixels);
        CopyScreen(SCREEN_BUFFER, screen, 0, 0, g_screenWidth - 1, g_screenHeight - 1, 0);
    }
}

// FUNCTION: SPEL 0x00428c90
void FillScreen(int screen, COLORREF color)
{
    int red = GetRValue(color);
    int green = GetGValue(color);
    int blue = GetBValue(color);
    int pitch;
    int* pixels;
    switch (screen)
    {
    case SCREEN_BACK:
        pixels = (int*)LockSurface(g_backSurface, &pitch);
        break;
    case SCREEN_BUFFER:
        pixels = (int*)LockSurface(g_bufferScreen, &pitch);
        break;
    default:
        FatalError("%s (%d) Illegal focus for fade-out\nFocus=%d", SOURCE, 162, screen);
        break;
    }
    unsigned short pixel = (((red << 6) | green) << 5) | blue;
    int pair = (pixel << 16) + pixel;
    int start = 0;
    for (int y = 0; y < g_screenHeight; y++)
    {
        for (int x = 0; x < g_screenWidth / 2; x++)
            pixels[start + x] = pair;
        start += pitch >> 2;
    }
    UnlockScreen(screen, pixels);
}

// FUNCTION: SPEL 0x00428da0
void FillPalette(int, PALETTEENTRY* palette, COLORREF color)
{
    int red = GetRValue(color);
    int green = GetGValue(color);
    int blue = GetBValue(color);
    for (int i = 0; i < 256; i++)
    {
        palette[i].peRed = red;
        palette[i].peGreen = green;
        palette[i].peBlue = blue;
    }
}

// Keeps the palette, because the flash is made with it.
// FUNCTION: SPEL 0x00428de0
void InitFlash()
{
    if (g_isPaletteMode)
    {
        GetPaletteColors(g_flashPalette, 0, 255);
        SetPaletteFlags(g_flashPalette, 0, 255, D3DPAL_READONLY, 1);
        g_flashFrame = 0;
    }
}

// FUNCTION: SPEL 0x00428e20
void EndFlash()
{
    if (g_isPaletteMode)
    {
        SetPaletteFlags(g_flashPalette, 0, 255, D3DPAL_READONLY, 1);
        SetPaletteColors(g_flashPalette, 0, 255);
    }
}

// FUNCTION: SPEL 0x00428e60
int UpdateFlash()
{
    if (g_isPaletteMode)
    {
        PALETTEENTRY color;
        color.peRed = 235;
        color.peGreen = 235;
        color.peBlue = 235;
        color.peFlags = 0;
        PALETTEENTRY palette[256];
        for (int i = 0; i < 256; i++)
            palette[i] = color;
        SetPaletteColors(palette, 0, 255);
        g_flashFrame++;
        return g_flashFrame >= 2;
    }
    ClearScreen(GetRenderfocus(), ConvertColor(15, 8));
    return 1;
}

// FUNCTION: SPEL 0x00428ef0
void InitFogChange()
{
}

// FUNCTION: SPEL 0x00428f00
int UpdateFogChange()
{
    if (!g_isFogChanging || g_objects[g_playerObject].m_chunk <= g_objects[g_playerObject].m_previousChunk)
        return 0;
    g_fogFrame++;
    if (g_fogFrame == g_fogInterval)
    {
        g_fogRed += 5;
        g_fogGreen += 2;
        g_fogBlue -= 5;
        g_d3dDevice.SetFogColor((((g_fogRed << 8) | g_fogGreen) << 8) | g_fogBlue);
        g_fogFrame = 0;
    }
    return 0;
}

// FUNCTION: SPEL 0x004290a0
void EndFogChange()
{
}

// SYNTHETIC: SPEL 0x004290b0
// $CRT_CPP_Initializer
