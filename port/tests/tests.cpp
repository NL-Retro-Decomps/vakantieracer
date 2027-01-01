// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2027 The vakantieracer contributors
// Additional attribution term under GPL section 7(b): see NOTICE.md
// Tests of what stands in for Windows. They need nothing of the game.
#include <filesystem>
#include <fstream>
#include <io.h>
#include <iterator>
#include <stdlib.h>
#include <string>
#include <windows.h>

#include "../platform/files.h"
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

static void TestFiles(const fs::path& folder)
{
    Write(folder / "game/Raser.INI", "x");
    Write(folder / "game/rcs.IND", "x");
    CHECK(PortHasGame((folder / "game").string()));
    CHECK(!PortHasGame((folder / "save").string()));
    CHECK(PortFindFile("raser.ini") == (folder / "game/Raser.INI").string());
    CHECK(PortFindFile("C:\\RASER.ini") == (folder / "game/Raser.INI").string());
    CHECK(PortFindFile("nothing").empty());
    CHECK(PortFindFile("..\\game\\raser.ini").empty());
    // From the CD, or else from the folder of the game.
    CHECK(PortFindFile("D:\\DATA\\rcs.ind") == (folder / "game/rcs.IND").string());
    Write(folder / "cd/Data/RCS.ind", "cd");
    CHECK(PortFindFile("D:\\DATA\\rcs.ind") == (folder / "cd/Data/RCS.ind").string());
    // What is written never goes to the folder of the game.
    CHECK(PortPathToWrite("raser.ini") == (folder / "save/raser.ini").string());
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
    fs::remove_all(folder);
    puts(g_failures ? "FAILED" : "ok");
    return g_failures != 0;
}
