// The settings of the program's window. Original file: RED\Game\prog\gm_body.cpp.
// The skelet2d_ names come from the messages below, the other names are ours.
//
// FatalError gets the path and the line of the original source, so they are written out here.
#include <string.h>

#include "../dxdraw/initlib.h"

#define SOURCE "D:\\Work\\RED\\Game\\prog\\gm_body.cpp"
#define ALREADY_CALLED "%s(%d) - Function: %s - Unable to adjust settings, 'skelet2d_init' already called.\n"

// The members lie at odd addresses, so the record is packed.
#pragma pack(push, 1)
struct Settings
{
    int m_resolution;
    char m_programName[33];
    char m_indexFilename[16];
    char m_imageFilename[16];
    int m_mouseType;
    int m_sound;
    int m_soundBuffers;
    char m_lowPalette[16];
    char m_highPalette[16];
    int m_showPalette;
    int m_initialised;
    int m_renderfocus;
    int m_unk0x7d;
    int m_unk0x81;
    int m_unk0x85;
    int m_debug;
    int m_windowed;
};
#pragma pack(pop)

// GLOBAL: SPEL 0x004f9fc8
Settings g_settings = {
    0, "Davilex Game", "Resource.ind", "Resource.img", 1, 1, 60, "Pallow.pcx", "Palhigh.pcx",
    0, 0, 2, // m_renderfocus
};

// FUNCTION: SPEL 0x00433d30
void skelet2d_set_resolution(int value)
{
    if (g_settings.m_initialised == 1)
        FatalError(ALREADY_CALLED, SOURCE, 67, "skelet2d_set_resolution()");
    g_settings.m_resolution = value;
}

// FUNCTION: SPEL 0x00433d70
int GetResolution()
{
    return g_settings.m_resolution;
}

// A name of 31 characters keeps what was in [31]: the original ends the text one place too far.
// FUNCTION: SPEL 0x00433d80
void skelet2d_set_program_name(const char* name)
{
    if (g_settings.m_initialised == 1)
        FatalError(ALREADY_CALLED, SOURCE, 91, "skelet2d_set_program_name()");
    strncpy(g_settings.m_programName, name, 31);
    g_settings.m_programName[32] = 0;
}

// FUNCTION: SPEL 0x00433dc0
char*GetProgramName()
{
    return g_settings.m_programName;
}

// Does not match yet. The original copies the five bytes of ".img" and ".ind" through registers, as
// memcpy does, but finds the end of the text as strcat does. Neither gives the same code.
// FUNCTION: SPEL 0x00433dd0
void skelet2d_set_image_filename(const char* name)
{
    if (g_settings.m_initialised == 1)
        FatalError(ALREADY_CALLED, SOURCE, 115, "skelet2d_set_image_filename()");
    strncpy(g_settings.m_imageFilename, name, 8);
    strcpy(g_settings.m_indexFilename, g_settings.m_imageFilename);
    g_settings.m_imageFilename[9] = 0;
    g_settings.m_indexFilename[9] = 0;
    strcat(g_settings.m_imageFilename, ".img");
    strcat(g_settings.m_indexFilename, ".ind");
}

// FUNCTION: SPEL 0x00433e80
char*GetImageFilename()
{
    return g_settings.m_imageFilename;
}

// FUNCTION: SPEL 0x00433e90
void skelet2d_set_mouse_type(int value)
{
    if (g_settings.m_initialised == 1)
        FatalError(ALREADY_CALLED, SOURCE, 145, "skelet2d_set_mouse_type()");
    if (value < 1 || value > 2)
        FatalError("%s(%d) - Function: %s - Illegal mouse type %d. Legal values are in the range [%d..%d].\n",
                   SOURCE, 150, "skelet2d_set_mouse_type()", value, 1, 2);
    g_settings.m_mouseType = value;
}

// FUNCTION: SPEL 0x00433ef0
int GetMouseType()
{
    return g_settings.m_mouseType;
}

// FUNCTION: SPEL 0x00433f00
void skelet2d_set_sound(int value)
{
    if (value < 0 || value > 1)
        FatalError("%s(%d) - Function: %s - Illegal sound setting %d. Legal values are %d and %d.\n",
                   SOURCE, 181, "skelet2d_set_sound()", value, 0, 1);
    g_settings.m_sound = value;
}

// FUNCTION: SPEL 0x00433f40
int GetSound()
{
    return g_settings.m_sound;
}

// FUNCTION: SPEL 0x00433f50
void skelet2d_set_sound_buffers(int value)
{
    if (g_settings.m_initialised == 1)
        FatalError(ALREADY_CALLED, SOURCE, 204, "skelet2d_set_sound_buffers()");
    g_settings.m_soundBuffers = value;
}

// FUNCTION: SPEL 0x00433f90
int GetSoundBuffers()
{
    return g_settings.m_soundBuffers;
}

// FUNCTION: SPEL 0x00433fa0
void SetUnk0x7d(int value)
{
    g_settings.m_unk0x7d = value;
}

// FUNCTION: SPEL 0x00433fb0
int GetUnk0x7d()
{
    return g_settings.m_unk0x7d;
}

// FUNCTION: SPEL 0x00433fc0
void SetUnk0x81(int value)
{
    g_settings.m_unk0x81 = value;
}

// FUNCTION: SPEL 0x00433fd0
int GetUnk0x81()
{
    return g_settings.m_unk0x81;
}

// FUNCTION: SPEL 0x00433fe0
void SetUnk0x85(int value)
{
    g_settings.m_unk0x85 = value;
}

// FUNCTION: SPEL 0x00433ff0
int GetUnk0x85()
{
    return g_settings.m_unk0x85;
}

// FUNCTION: SPEL 0x00434000
void skelet2d_set_palette_filename(const char* low, const char* high)
{
    if (g_settings.m_initialised == 1)
        FatalError(ALREADY_CALLED, SOURCE, 293, "skelet2d_set_palette_filename()");
    strncpy(g_settings.m_lowPalette, low, 12);
    strncpy(g_settings.m_highPalette, high, 12);
}

// FUNCTION: SPEL 0x00434050
char*GetLowPalette()
{
    return g_settings.m_lowPalette;
}

// FUNCTION: SPEL 0x00434060
void skelet2d_set_show_palette(int value)
{
    if (g_settings.m_initialised == 1)
        FatalError(ALREADY_CALLED, SOURCE, 317, "skelet2d_set_show_palette()");
    if (value < 0 || value > 1)
        FatalError("%s(%d) - Function: %s - Illegal show setting %d. Legal values are %d and %d.\n",
                   SOURCE, 322, "skelet2d_set_show_palette()", value, 0, 1);
    g_settings.m_showPalette = value;
}

// FUNCTION: SPEL 0x004340c0
int GetShowPalette()
{
    return g_settings.m_showPalette;
}

// FUNCTION: SPEL 0x004340d0
void skelet2d_set_debug(int value)
{
    if (g_settings.m_initialised == 1)
        FatalError(ALREADY_CALLED, SOURCE, 343, "skelet2d_set_debug()");
    if (value != 0 && value != 1)
        FatalError("%s(%d) - Function: %s - Illegal debug setting %d. Legal values are %d and %d.\n",
                   SOURCE, 348, "skelet2d_set_debug()", value, 0, 1);
    g_settings.m_debug = value;
}

// FUNCTION: SPEL 0x00434130
int GetDebug()
{
    return g_settings.m_debug;
}

// FUNCTION: SPEL 0x00434140
void skelet2d_set_windowed(int value)
{
    if (g_settings.m_initialised == 1)
        FatalError(ALREADY_CALLED, SOURCE, 368, "skelet2d_set_windowed()");
    if (value != 0 && value != 1)
        FatalError("%s(%d) - Function: %s - Illegal debug setting %d. Legal values are %d and %d.\n",
                   SOURCE, 373, "skelet2d_set_windowed()", value, 0, 1);
    g_settings.m_windowed = value;
}

// FUNCTION: SPEL 0x004341a0
int GetWindowed()
{
    return g_settings.m_windowed;
}

// FUNCTION: SPEL 0x004341b0
void skelet2d_set_renderfocus(int value)
{
    if (g_settings.m_initialised == 1)
        FatalError(ALREADY_CALLED, SOURCE, 395, "skelet2d_set_renderfocus()");
    switch (value)
    {
    case 0:
        g_settings.m_renderfocus = 1;
        break;
    case 1:
        g_settings.m_renderfocus = 2;
        break;
    default:
        FatalError("%s(%d) - Function: %s - Illegal parameter %d.\n", SOURCE, 407, "skelet2d_set_renderfocus()", value);
    }
}

// FUNCTION: SPEL 0x00434220
int GetRenderfocus()
{
    return g_settings.m_renderfocus;
}
