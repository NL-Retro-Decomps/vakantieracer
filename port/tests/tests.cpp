// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
// Tests of what stands in for Windows. They need nothing of the game.
#include <SDL3/SDL.h>
#include <dsound.h>
#include <filesystem>
#include <fstream>
#include <io.h>
#include <iterator>
#include <stdlib.h>
#include <string>
#include <windows.h>

#include "../platform/commands.h"
#include "../platform/controller.h"
#include "../platform/enhanced.h"
#include "../platform/files.h"
#include "../platform/mixer.h"
#include "../platform/port.h"
#include "../platform/surface.h"

namespace fs = std::filesystem;

int PortRandom();

static int g_failures = 0;

#define CHECK(condition) \
    if (!(condition)) \
    { \
        printf("%s:%d: %s\n", __FILE__, __LINE__, #condition); \
        g_failures++; \
    }

static void Write(const fs::path& path, const char* text)
{
    std::ofstream(path, std::ios::binary) << text;
}

static std::string Read(const fs::path& path)
{
    std::ifstream file(path, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
}

static bool SameFile(const fs::path& path, const fs::path& wanted)
{
#ifdef _WIN32
    // There it doesn't matter how a name is spelled.
    std::error_code error;
    return fs::equivalent(path, wanted, error) || (!fs::exists(path) && path == wanted);
#else
    return path == wanted;
#endif
}

static void TestFiles(const fs::path& folder)
{
    Write(folder / "game/Raser.INI", "x");
    Write(folder / "game/rcs.IND", "x");
    CHECK(PortHasGame((folder / "game").string()));
    CHECK(!PortHasGame((folder / "save").string()));
    CHECK(SameFile(PortFindFile("raser.ini"), folder / "game/Raser.INI"));
    CHECK(SameFile(PortFindFile("C:\\RASER.ini"), folder / "game/Raser.INI"));
    CHECK(PortFindFile("nothing").empty());
    CHECK(PortFindFile("..\\game\\raser.ini").empty());
    // From the CD, or else from the folder of the game.
    CHECK(SameFile(PortFindFile("D:\\DATA\\rcs.ind"), folder / "game/rcs.IND"));
    Write(folder / "cd/Data/RCS.ind", "cd");
    CHECK(SameFile(PortFindFile("D:\\DATA\\rcs.ind"), folder / "cd/Data/RCS.ind"));
    // What is written never goes to the folder of the game.
    CHECK(SameFile(PortPathToWrite("raser.ini"), folder / "save/raser.ini"));
    CHECK(PortPathToWrite("D:\\raser.ini").empty());
    _finddata_t file;
    CHECK(_findfirst("rcs.ind", &file) != -1 && file.size == 1);
    CHECK(_findfirst("rcs.xxx", &file) == -1);
}

static void TestSettings(const fs::path& folder)
{
    Write(folder / "game/test.ini",
          "; text\r\n[ONE]\r\nkey = 12 \r\n;key=13\r\nname=\"a b\"\r\n\r\n[Two]\r\nkey=-5x\r\n[one]\r\nlast=1");
    char text[20];
    CHECK(GetPrivateProfileIntA("one", "KEY", 0, "C:\\test.ini") == 12);
    CHECK((int) GetPrivateProfileIntA("TWO", "key", 0, "C:\\test.ini") == -5);
    CHECK(GetPrivateProfileIntA("one", "last", 7, "C:\\test.ini") == 7);
    CHECK(GetPrivateProfileStringA("one", "name", "", text, sizeof(text), "C:\\test.ini") == 3 && !strcmp(text, "a b"));
    CHECK(GetPrivateProfileStringA("one", "none", "other", text, 4, "C:\\test.ini") == 3 && !strcmp(text, "oth"));
    std::string before = Read(folder / "game/test.ini");
    CHECK(WritePrivateProfileStringA("one", "key", "14", "C:\\test.ini"));
    CHECK(WritePrivateProfileStringA("one", "new", "15", "C:\\test.ini"));
    CHECK(WritePrivateProfileStringA("three", "key", "16", "C:\\test.ini"));
    CHECK(Read(folder / "game/test.ini") == before);
    CHECK(Read(folder / "save/test.ini") ==
          "; text\r\n[ONE]\r\nkey=14\r\n;key=13\r\nname=\"a b\"\r\nnew=15\r\n\r\n[Two]\r\nkey=-5x\r\n[one]\r\nlast=1\r\n"
          "[three]\r\nkey=16\r\n");
    CHECK(GetPrivateProfileIntA("one", "key", 0, "C:\\test.ini") == 14);
    // Written by the game as an ordinary file.
    FILE* file = PortOpenFile("C:\\test.ini", "wb");
    fputs("[one]\nkey=17\n", file);
    fclose(file);
    CHECK(GetPrivateProfileIntA("one", "key", 0, "C:\\test.ini") == 17);
}

static void TestLibrary()
{
    char drive[4], folder[20], name[20], extension[20], path[40];
    _splitpath("c:\\a.b\\file", drive, folder, name, extension);
    CHECK(!strcmp(drive, "c:") && !strcmp(folder, "\\a.b\\") && !strcmp(name, "file") && !*extension);
    _splitpath("file.a.b", drive, folder, name, extension);
    CHECK(!*drive && !*folder && !strcmp(name, "file.a") && !strcmp(extension, ".b"));
    _makepath(path, "D", "\\DATA", "rcs", "img");
    CHECK(!strcmp(path, "D:\\DATA\\rcs.img"));
    memset(path, 'x', sizeof(path));
    CHECK(_snprintf(path, 3, "%d", 12345) == -1 && !memcmp(path, "123x", 4));
    CHECK(_snprintf(path, 6, "%d", 12345) == 5 && !strcmp(path, "12345"));
    CHECK(wsprintf(path, "%s%d", "L", 3) == 2 && !strcmp(path, "L3"));
    // The well-known first numbers of Visual C++.
    CHECK(PortRandom() == 41);
    CHECK(PortRandom() == 18467);
    CHECK(PortRandom() == 6334);
    BYTE* memory = (BYTE*) LocalAlloc(LPTR, 10);
    memory[9] = 5;
    memory = (BYTE*) LocalReAlloc(memory, 1000, LMEM_ZEROINIT | LMEM_MOVEABLE);
    CHECK(memory[9] == 5 && !memory[10] && !memory[999]);
    CHECK(!LocalFree(memory));
}

static WORD GetPixel(IDirectDrawSurface* surface, int x, int y)
{
    DDSURFACEDESC description;
    surface->Lock(NULL, &description, DDLOCK_WAIT, NULL);
    WORD pixel = ((WORD*) ((BYTE*) description.lpSurface + y * description.lPitch))[x];
    surface->Unlock(NULL);
    return pixel;
}

static void TestSurfaces()
{
    IDirectDraw* directDraw;
    IDirectDrawSurface* small;
    IDirectDrawSurface* large;
    DirectDrawCreate(NULL, &directDraw, NULL);
    DDSURFACEDESC description = {};
    description.dwFlags = DDSD_WIDTH | DDSD_HEIGHT;
    description.dwWidth = description.dwHeight = 3;
    directDraw->CreateSurface(&description, &small, NULL);
    description.dwWidth = description.dwHeight = 6;
    directDraw->CreateSurface(&description, &large, NULL);
    DDBLTFX effects = {};
    effects.dwFillColor = 0x1234;
    large->Blt(NULL, NULL, NULL, DDBLT_COLORFILL, &effects);
    RECT corner = {2, 2, 3, 3};
    effects.dwFillColor = 0x4321;
    small->Blt(&corner, NULL, NULL, DDBLT_COLORFILL, &effects);
    DDCOLORKEY key = {0, 0};
    small->SetColorKey(DDCKEY_SRCBLT, &key);
    CHECK(large->Blt(NULL, small, NULL, DDBLT_KEYSRC, NULL) == DD_OK);
    CHECK(GetPixel(large, 3, 3) == 0x1234 && GetPixel(large, 4, 4) == 0x4321 && GetPixel(large, 5, 5) == 0x4321);
    RECT outside = {2, 2, 7, 3};
    CHECK(large->Blt(&outside, small, NULL, 0, NULL) != DD_OK);
    IDirect3DTexture2* from;
    IDirect3DTexture2* to;
    small->QueryInterface(IID_IDirect3DTexture2, (void**) &from);
    large->QueryInterface(IID_IDirect3DTexture2, (void**) &to);
    CHECK(to->Load(from) != D3D_OK);
    CHECK(from->Release() == 1 && small->Release() == 0);
    to->Release();
    large->Release();
    directDraw->Release();
}

static const WORD RED = 0xf800;
static const WORD GREEN = 0x07e0;
static const WORD BLUE = 0x001f;

static D3DLVERTEX MakeCorner(float x, float y, float z, DWORD color, float u, float v)
{
    D3DLVERTEX corner;
    memset(&corner, 0, sizeof(corner));
    corner.x = x;
    corner.y = y;
    corner.z = z;
    corner.color = color;
    corner.tu = u;
    corner.tv = v;
    return corner;
}

// Draws on a screen of 8 by 8. Needs a graphics card, or a program that stands in for one.
static void TestPicture()
{
    SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "offscreen");
    if (!SDL_Init(SDL_INIT_VIDEO) || !PortStartRenderer(NULL))
    {
        printf("no graphics card: the picture is not tested\n");
        return;
    }
    IDirectDraw* directDraw;
    IDirectDraw2* directDraw2;
    IDirectDrawSurface* screen;
    IDirectDrawSurface* copy;
    IDirectDrawSurface* picture;
    DirectDrawCreate(NULL, &directDraw, NULL);
    directDraw->QueryInterface(IID_IDirectDraw2, (void**) &directDraw2);
    DDSURFACEDESC description = {};
    description.dwFlags = DDSD_WIDTH | DDSD_HEIGHT;
    description.dwWidth = description.dwHeight = 8;
    directDraw->CreateSurface(&description, &screen, NULL);
    directDraw->CreateSurface(&description, &copy, NULL);
    description.dwWidth = description.dwHeight = 2;
    directDraw->CreateSurface(&description, &picture, NULL);

    IDirect3D2* direct3D;
    IDirect3DDevice2* device;
    IDirect3DViewport2* viewport;
    IDirect3DMaterial2* material;
    directDraw2->QueryInterface(IID_IDirect3D2, (void**) &direct3D);
    direct3D->CreateDevice(IID_IDirect3DHALDevice, screen, &device);
    direct3D->CreateViewport(&viewport, NULL);
    direct3D->CreateMaterial(&material, NULL);
    device->AddViewport(viewport);
    D3DVIEWPORT2 place = {sizeof(place), 0, 0, 8, 8, -1.0f, 1.0f, 2.0f, 2.0f, 0.0f, 1.0f};
    viewport->SetViewport2(&place);
    device->SetCurrentViewport(viewport);
    D3DMATERIAL blue = {};
    blue.diffuse.b = 1.0f;
    material->SetMaterial(&blue);
    D3DMATERIALHANDLE handle;
    material->GetHandle(device, &handle);
    viewport->SetBackground(handle);
    D3DRECT all = {{0}, {0}, {8}, {8}};
    viewport->Clear(1, &all, D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER);
    CHECK(GetPixel(screen, 0, 0) == BLUE && GetPixel(screen, 7, 7) == BLUE);

    // The left half, red; then all of it behind that, green; then the same from the back, which is not drawn.
    D3DLVERTEX half[] = {MakeCorner(-1, -1, 0.2f, 0xffff0000, 0, 1), MakeCorner(-1, 1, 0.2f, 0xffff0000, 0, 0),
                         MakeCorner(0, -1, 0.2f, 0xffff0000, 1, 1), MakeCorner(0, 1, 0.2f, 0xffff0000, 1, 0)};
    CHECK(device->DrawPrimitive(D3DPT_TRIANGLESTRIP, D3DVT_LVERTEX, half, 4, 0) == D3D_OK);
    D3DLVERTEX whole[] = {MakeCorner(-1, -1, 0.5f, 0xff00ff00, 0, 1), MakeCorner(-1, 1, 0.5f, 0xff00ff00, 0, 0),
                          MakeCorner(1, 1, 0.5f, 0xff00ff00, 1, 0), MakeCorner(1, -1, 0.5f, 0xff00ff00, 1, 1)};
    CHECK(device->DrawPrimitive(D3DPT_TRIANGLEFAN, D3DVT_LVERTEX, whole, 4, 0) == D3D_OK);
    WORD back[] = {0, 2, 1, 0, 3, 2};
    for (D3DLVERTEX& corner : whole)
        corner.z = 0.1f;
    CHECK(device->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, D3DVT_LVERTEX, whole, 4, back, 6, 0) == D3D_OK);
    CHECK(GetPixel(screen, 1, 1) == RED && GetPixel(screen, 2, 6) == RED);
    CHECK(GetPixel(screen, 6, 1) == GREEN && GetPixel(screen, 5, 6) == GREEN);

    // A picture of which one pixel is not drawn.
    DDBLTFX effects = {};
    effects.dwFillColor = BLUE;
    picture->Blt(NULL, NULL, NULL, DDBLT_COLORFILL, &effects);
    RECT corner = {0, 0, 1, 1};
    effects.dwFillColor = 0;
    picture->Blt(&corner, NULL, NULL, DDBLT_COLORFILL, &effects);
    DDCOLORKEY key = {0, 0};
    picture->SetColorKey(DDCKEY_SRCBLT, &key);
    IDirect3DTexture2* texture;
    picture->QueryInterface(IID_IDirect3DTexture2, (void**) &texture);
    texture->GetHandle(device, &handle);
    device->SetRenderState(D3DRENDERSTATE_TEXTUREHANDLE, handle);
    device->SetRenderState(D3DRENDERSTATE_COLORKEYENABLE, TRUE);
    for (D3DLVERTEX& vertex : whole)
        vertex.color = 0xffffffff;
    device->DrawPrimitive(D3DPT_TRIANGLEFAN, D3DVT_LVERTEX, whole, 4, 0);
    CHECK(GetPixel(screen, 1, 1) == RED && GetPixel(screen, 6, 1) == BLUE && GetPixel(screen, 1, 6) == BLUE);

    // Half of it over what is there, and the copy of a screen that is only on the card.
    device->SetRenderState(D3DRENDERSTATE_TEXTUREHANDLE, 0);
    device->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, TRUE);
    device->SetRenderState(D3DRENDERSTATE_SRCBLEND, D3DBLEND_ONE);
    device->SetRenderState(D3DRENDERSTATE_DESTBLEND, D3DBLEND_ONE);
    for (D3DLVERTEX& vertex : whole)
        vertex.color = 0xff00ff00;
    device->DrawPrimitive(D3DPT_TRIANGLEFAN, D3DVT_LVERTEX, whole, 4, 0);
    CHECK(copy->Blt(NULL, screen, NULL, 0, NULL) == DD_OK);
    CHECK(GetPixel(copy, 1, 1) == (RED | GREEN) && GetPixel(copy, 6, 6) == (GREEN | BLUE));
    CHECK(GetPixel(screen, 1, 1) == (RED | GREEN));

    texture->Release();
    device->Release();
    viewport->Release();
    material->Release();
    direct3D->Release();
    for (IDirectDrawSurface* surface : {screen, copy, picture})
        CHECK(surface->Release() == 0);
    directDraw2->Release();
    directDraw->Release();
    PortCloseWindow();
}

static const Enhanced ENHANCED = {true, true, VIEW_TWICE, EDGES_SMOOTH, true};

static void TestShapes()
{
    Enhanced choices = ENHANCED;
    CHECK(PortGetShape(640, 480, 1920, 1080, choices) == (PictureShape{1920, 1080, 240, 1440, true}));
    CHECK(PortGetShape(640, 480, 600, 800, choices) == (PictureShape{600, 450, 0, 600, true}));
    CHECK(PortGetShape(640, 480, 0, 0, choices) == PortGetPlainShape(640, 480));
    choices.m_edges = EDGES_SMOOTHER;
    CHECK(PortGetShape(640, 480, 1920, 1080, choices) == (PictureShape{3840, 2160, 480, 2880, true}));
    CHECK(PortGetShape(640, 480, 5120, 1440, choices) == (PictureShape{5120, 1440, 1600, 1920, true}));
    choices.m_isWide = false;
    choices.m_edges = EDGES_ORIGINAL;
    CHECK(PortGetShape(640, 480, 1920, 1080, choices) == (PictureShape{1440, 1080, 0, 1440, false}));
    choices.m_isOn = false;
    CHECK(PortGetShape(640, 480, 1920, 1080, choices) == PortGetPlainShape(640, 480));

    RenderArea place = PortFitPicture(PortGetPlainShape(640, 480), 1920, 1080);
    CHECK(place.m_left == 240 && place.m_top == 0 && place.m_width == 1440 && place.m_height == 1080);
    place = PortFitPicture({1920, 1080, 240, 1440, true}, 1920, 1080);
    CHECK(place.m_left == 0 && place.m_top == 0 && place.m_width == 1920 && place.m_height == 1080);
    place = PortFitPicture(PortGetPlainShape(1280, 1024), 800, 900);
    CHECK(place.m_left == 0 && place.m_top == 150 && place.m_width == 800 && place.m_height == 600);

    // Red, and three pixels that can't be seen; then four of white.
    uint8_t pixels[4 * 2 * 4];
    memset(pixels, 255, sizeof(pixels));
    for (int i : {1, 4, 5})
        memset(pixels + i * 4, 0, 4);
    pixels[1] = pixels[2] = 0;
    std::vector<TextureLevel> levels = MakeLevels(4, 2, pixels);
    CHECK(levels.size() == 1 && levels[0].m_width == 2 && levels[0].m_height == 1);
    CHECK(levels[0].m_pixels == (std::vector<uint8_t>{255, 0, 0, 64, 255, 255, 255, 255}));
}

static void TestEnhanced()
{
    Enhanced choices = PortLoadEnhanced();
    CHECK(choices.m_isOn && choices.m_isWide && choices.m_edges == EDGES_SMOOTH);
    choices.m_edges = EDGES_SMOOTHER;
    choices.m_isWide = false;
    PortSaveEnhanced(choices);
    choices = PortLoadEnhanced();
    CHECK(choices.m_isOn && !choices.m_isWide && choices.m_edges == EDGES_SMOOTHER && choices.m_view == VIEW_TWICE);
    WritePrivateProfileStringA("ENHANCED", "VIEW", "9", "window.ini");
    CHECK(PortLoadEnhanced().m_view == VIEW_TWICE);

    // There is no window, so nothing is enhanced until the test says how large it is.
    PortUseEnhanced(ENHANCED);
    CHECK(!PortGetEnhanced().m_isOn && PortGetVisibleChunks(30, 200) == 30);
    PortSetWindowSize(64, 24);
    CHECK(PortGetEnhanced().m_isOn && PortGetVisibleChunks(30, 200) == 60);
    CHECK(PortGetVisibleChunks(30, 50) == 49 && PortGetVisibleChunks(30, 20) == 30);
    PortSetWindowSize(0, 0);
}

// A screen of 8 by 8 in a window that is twice as wide as 4 by 3.
static void TestWidePicture()
{
    SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "offscreen");
    if (!SDL_Init(SDL_INIT_VIDEO) || !PortStartRenderer(NULL))
    {
        printf("no graphics card: the enhanced picture is not tested\n");
        return;
    }
    PortUseEnhanced(ENHANCED);
    PortSetWindowSize(64, 24);
    RenderTarget* screen = PortCreateTarget(8, 8);
    RenderTarget* copy = PortCreateTarget(8, 8);
    PortClear(screen, true, 0xff0000ff, true);
    CHECK(PortGetSideSpace() == 0.5f);
    // From the left edge of the window to the middle.
    RenderVertex corners[6] = {};
    const float places[6][2] = {{-2, -1}, {-2, 1}, {0, 1}, {-2, -1}, {0, 1}, {0, -1}};
    for (int i = 0; i < 6; i++)
    {
        corners[i].m_x = places[i][0];
        corners[i].m_y = places[i][1];
        corners[i].m_w = 1.0f;
        corners[i].m_color = 0xffff0000;
        corners[i].m_specular = 0xff000000;
    }
    RenderState state = {};
    PortDraw(screen, NULL, state, corners, 6);
    PortCopyTarget(screen, {0, 0, 8, 8}, copy, {0, 0, 8, 8});
    int width, height;
    std::vector<uint8_t> pixels;
    CHECK(PortReadWholeTarget(copy, width, height, pixels) && width == 64 && height == 24);
    auto isRed = [&](int x, int y) { return pixels[(y * width + x) * 4] == 255 && !pixels[(y * width + x) * 4 + 2]; };
    auto isBlue = [&](int x, int y) { return !pixels[(y * width + x) * 4] && pixels[(y * width + x) * 4 + 2] == 255; };
    CHECK(isRed(1, 12) && isRed(31, 1) && isBlue(33, 12) && isBlue(63, 22));
    // The game sees only the middle.
    width = 8;
    pixels.assign(8 * 8 * 4, 0);
    CHECK(PortReadTarget(copy, pixels.data()) && isRed(0, 4) && isRed(3, 4) && isBlue(5, 4) && isBlue(7, 7));
    // What the game paints itself has the size of the game again.
    PortWriteTarget(copy, pixels.data());
    CHECK(PortReadWholeTarget(copy, width, height, pixels) && width == 8 && height == 8 && isRed(1, 1));
    PortSetWindowSize(0, 0);
    PortClear(screen, true, 0xff0000ff, true);
    CHECK(PortReadWholeTarget(screen, width, height, pixels) && width == 8 && height == 8 && isBlue(1, 1));
    PortDeleteTarget(screen);
    PortDeleteTarget(copy);
    PortCloseWindow();
}

static bool IsNear(float a, float b)
{
    return fabsf(a - b) < 0.01f;
}

// Most of it without a sound card and with the clock off, so that the test itself asks for every piece of sound.
static void TestSound()
{
    WAVEFORMATEX format = {WAVE_FORMAT_PCM, 1, MIXER_RATE, MIXER_RATE, 1, 8, 0};
    DSBUFFERDESC description = {sizeof(description), DSBCAPS_CTRLDEFAULT, 4800, 0, &format};
    SDL_SetHint(SDL_HINT_AUDIO_DRIVER, "none of them");
    IDirectSound* directSound;
    CHECK(DirectSoundCreate(NULL, &directSound, NULL) == DS_OK);
    PortStopSound();
    IDirectSoundBuffer* sound;
    CHECK(directSound->CreateSoundBuffer(&description, &sound, NULL) == DS_OK);
    void* data;
    DWORD size;
    CHECK(sound->Lock(0, 4800, &data, &size, NULL, NULL, 0) == DS_OK && size == 4800);
    memset(data, 192, size); // half of the loudest
    sound->Unlock(data, size, NULL, 0);

    static float out[9600 * 2];
    DWORD status;
    PortMixSound(out, 100);
    CHECK(out[0] == 0.0f);

    // Once, to its end.
    sound->Play(0, 0, 0);
    PortMixSound(out, 4700);
    CHECK(sound->GetStatus(&status) == DS_OK && status == DSBSTATUS_PLAYING);
    CHECK(IsNear(out[0], 0.5f) && IsNear(out[1], 0.5f));
    PortMixSound(out, 200);
    CHECK(IsNear(out[0], 0.5f) && out[399] == 0.0f);
    CHECK(sound->GetStatus(&status) == DS_OK && status == 0);

    // Again and again, twice as slow, 6 dB softer, and 20 dB less on the left.
    sound->SetVolume(-602);
    sound->SetPan(2000);
    sound->SetFrequency(MIXER_RATE / 2);
    sound->Play(0, 0, DSBPLAY_LOOPING);
    PortMixSound(out, 9600);
    CHECK(IsNear(out[0], 0.025f) && IsNear(out[1], 0.25f));
    PortMixSound(out, 9600);
    CHECK(IsNear(out[9599 * 2 + 1], 0.25f));

    // A second one of the same sound, together with the first. Too much is not cut off.
    IDirectSoundBuffer* second;
    CHECK(directSound->DuplicateSoundBuffer(sound, &second) == DS_OK);
    CHECK(second->GetStatus(&status) == DS_OK && status == 0);
    DWORD frequency;
    second->SetFrequency(0);
    CHECK(second->GetFrequency(&frequency) == DS_OK && frequency == MIXER_RATE);
    for (IDirectSoundBuffer* buffer : {sound, second})
    {
        buffer->Stop();
        buffer->SetPan(0);
        buffer->SetVolume(-1);
        buffer->Play(0, 0, DSBPLAY_LOOPING);
    }
    PortMixSound(out, 100);
    CHECK(out[0] > 0.9f && out[0] < 1.0f);
    PortMuteSound(true);
    PortMixSound(out, 100);
    CHECK(out[0] == 0.0f);
    PortMuteSound(false);
    sound->Release();
    PortMixSound(out, 100);
    CHECK(IsNear(out[0], 0.5f));
    second->Release();
    directSound->Release();

    // Without a sound card the clock plays them.
    PortStartSound();
    CHECK(DirectSoundCreate(NULL, &directSound, NULL) == DS_OK);
    directSound->CreateSoundBuffer(&description, &sound, NULL);
    sound->Play(0, 0, 0);
    CHECK(sound->GetStatus(&status) == DS_OK && status == DSBSTATUS_PLAYING);
    SDL_Delay(150);
    CHECK(sound->GetStatus(&status) == DS_OK && status == 0);
    sound->Release();
    directSound->Release();
    PortStopSound();
    SDL_ResetHint(SDL_HINT_AUDIO_DRIVER);
}

static SDL_Joystick* Attach(SDL_JoystickType type, int axisCount, SDL_JoystickID& id)
{
    SDL_VirtualJoystickDesc description;
    SDL_INIT_INTERFACE(&description);
    description.type = type;
    description.naxes = axisCount;
    description.nbuttons = type == SDL_JOYSTICK_TYPE_GAMEPAD ? SDL_GAMEPAD_BUTTON_COUNT : 8;
    description.nhats = type == SDL_JOYSTICK_TYPE_GAMEPAD ? 0 : 1;
    id = SDL_AttachVirtualJoystick(&description);
    return SDL_OpenJoystick(id);
}

static void TestControllers()
{
    // Not the ones that are really there.
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI, "0");
    SDL_SetHint(SDL_HINT_JOYSTICK_LINUX_CLASSIC, "0");
    if (!SDL_InitSubSystem(SDL_INIT_GAMEPAD))
    {
        printf("No controllers: %s\n", SDL_GetError());
        return;
    }
    int count = 0;
    SDL_free(SDL_GetJoysticks(&count));
    if (count)
    {
        puts("The controllers are not tested: a real one is connected");
        return;
    }
    StickState none = PortReadStick(false);
    CHECK(none.m_x == 0 && none.m_y == 0 && !none.m_buttons[0]);

    SDL_JoystickID id;
    SDL_Joystick* pad = Attach(SDL_JOYSTICK_TYPE_GAMEPAD, SDL_GAMEPAD_AXIS_COUNT, id);
    SDL_SetJoystickVirtualAxis(pad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER, -32768); // not pressed
    SDL_SetJoystickVirtualAxis(pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, -32768);
    SDL_SetJoystickVirtualAxis(pad, SDL_GAMEPAD_AXIS_LEFTX, 5000); // not quite in the middle
    SDL_UpdateJoysticks();
    StickState state = PortReadStick(false);
    CHECK(state.m_x == 0 && state.m_y == 0 && !state.m_buttons[2]);
    CHECK(!PortReadStick(true).m_buttons[2]);
    SDL_SetJoystickVirtualAxis(pad, SDL_GAMEPAD_AXIS_LEFTX, -32768);
    SDL_SetJoystickVirtualAxis(pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, 32767);
    SDL_SetJoystickVirtualButton(pad, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, true);
    SDL_UpdateJoysticks();
    state = PortReadStick(true);
    CHECK(state.m_x == -STICK_END && state.m_y == -STICK_END);
    CHECK(state.m_buttons[2] && state.m_buttons[3] && !state.m_buttons[0] && !state.m_buttons[1]);
    // As a joystick the third button is the handbrake, and no gas.
    state = PortReadStick(false);
    CHECK(state.m_y == -STICK_END && state.m_buttons[2] && !state.m_buttons[3]);
    SDL_SetJoystickVirtualButton(pad, SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, false);
    SDL_SetJoystickVirtualButton(pad, SDL_GAMEPAD_BUTTON_WEST, true);
    SDL_SetJoystickVirtualAxis(pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER, -32768);
    SDL_SetJoystickVirtualAxis(pad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER, 0);
    SDL_UpdateJoysticks();
    state = PortReadStick(false);
    CHECK(state.m_buttons[0] && !state.m_buttons[2] && abs(state.m_y - STICK_END / 2) < 300);
    SDL_CloseJoystick(pad);
    SDL_DetachVirtualJoystick(id);
    SDL_UpdateJoysticks();

    // After that one went away, a wheel whose pedals have the highest number when they are up.
    SDL_Joystick* wheel = Attach(SDL_JOYSTICK_TYPE_WHEEL, 4, id);
    SDL_SetJoystickVirtualAxis(wheel, 2, 32767);
    SDL_SetJoystickVirtualAxis(wheel, 3, 32767);
    SDL_UpdateJoysticks();
    state = PortReadStick(false);
    CHECK(state.m_x == 0 && state.m_y == 0);
    SDL_SetJoystickVirtualAxis(wheel, 0, 1000);
    SDL_SetJoystickVirtualAxis(wheel, 2, -32768);
    SDL_UpdateJoysticks();
    state = PortReadStick(false);
    CHECK(state.m_x == 1000 && state.m_y == -STICK_END);
    SDL_CloseJoystick(wheel);
    SDL_DetachVirtualJoystick(id);
    SDL_UpdateJoysticks();

    SDL_Joystick* stick = Attach(SDL_JOYSTICK_TYPE_FLIGHT_STICK, 2, id);
    SDL_SetJoystickVirtualAxis(stick, 1, 32767);
    SDL_SetJoystickVirtualButton(stick, 1, true);
    SDL_UpdateJoysticks();
    state = PortReadStick(false);
    CHECK(state.m_x == 0 && state.m_y == STICK_END && state.m_buttons[1] && !state.m_buttons[0]);
    SDL_SetJoystickVirtualAxis(stick, 1, 0);
    SDL_SetJoystickVirtualHat(stick, 0, SDL_HAT_LEFT);
    SDL_UpdateJoysticks();
    state = PortReadStick(false);
    CHECK(state.m_x == -STICK_END && state.m_y == 0);
    SDL_CloseJoystick(stick);
    SDL_DetachVirtualJoystick(id);
    SDL_UpdateJoysticks();
}

int main()
{
    fs::path folder = fs::temp_directory_path() / ("vakantieracer-test-" + std::to_string(time(NULL)));
    fs::create_directories(folder / "game");
    fs::create_directories(folder / "save");
    fs::create_directories(folder / "cd/Data");
    PortSetGameFolder((folder / "game").string());
    PortSetSaveFolder((folder / "save").string());
    PortSetCdFolder((folder / "cd").string());
    TestFiles(folder);
    TestSettings(folder);
    TestLibrary();
    TestSurfaces();
    TestSound();
    TestPicture();
    TestShapes();
    TestEnhanced();
    TestWidePicture();
    TestControllers();
    fs::remove_all(folder);
    puts(g_failures ? "FAILED" : "ok");
    return g_failures != 0;
}
